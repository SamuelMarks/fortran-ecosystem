# @file fortran/CMakeLists.txt
# @brief Builds per-era Fortran libraries (`fortran_serde_f57` ..
# `fortran_serde_f2023`), `../cdd-c` generated `fortran_serde_cdd_bind`,
# umbrella `fortran-serde`, and CMake/pkg-config install packages.

function(fortran_serde_add_era_lib target_name mod_subdir flags_list)
  set(_mod_dir "${CMAKE_BINARY_DIR}/mod/${mod_subdir}")
  file(MAKE_DIRECTORY "${_mod_dir}")
  add_library(${target_name} ${ARGN})
  set_target_properties(${target_name} PROPERTIES
    Fortran_MODULE_DIRECTORY "${_mod_dir}"
  )
  target_include_directories(${target_name}
    PUBLIC
      $<BUILD_INTERFACE:${_mod_dir}>
      $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include/fortran>
      $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/fortran-serde>
  )
  if(flags_list)
    target_compile_options(${target_name} PRIVATE ${flags_list})
  endif()
  target_link_libraries(${target_name}
    PUBLIC fortran_serde_c
    PRIVATE fortran_serde_instrumentation
  )
endfunction()

# Eras 1..6: Fixed-form 72-column legacy & FORTRAN 77 SDK libraries
fortran_serde_add_era_lib(fortran_serde_f57 f57 "${FORTRAN_SERDE_FIXED_FLAGS}"
  era/f57/fsrd57.f
)
fortran_serde_add_era_lib(fortran_serde_f58 f58 "${FORTRAN_SERDE_FIXED_FLAGS}"
  era/f58/fsrd58.f
)
fortran_serde_add_era_lib(fortran_serde_f60 f60 "${FORTRAN_SERDE_FIXED_FLAGS}"
  era/f60/fsrd60.f
)
fortran_serde_add_era_lib(fortran_serde_f62 f62 "${FORTRAN_SERDE_FIXED_FLAGS}"
  era/f62/fsrd62.f
)
fortran_serde_add_era_lib(fortran_serde_f66 f66 "${FORTRAN_SERDE_FIXED_FLAGS}"
  era/f66/fsrd66.f
)
fortran_serde_add_era_lib(fortran_serde_f77 f77 "${FORTRAN_SERDE_FIXED_FLAGS}"
  era/f77/fsrd77.f
)

# Eras 7..8: Free-form Fortran 90 & Fortran 95 module libraries
fortran_serde_add_era_lib(fortran_serde_f90 f90 "${FORTRAN_SERDE_F90_FLAGS}"
  era/f90/fortran_serde_f90.f90
)
fortran_serde_add_era_lib(fortran_serde_f95 f95 "${FORTRAN_SERDE_F95_FLAGS}"
  era/f95/fortran_serde_f95.f95
)
target_link_libraries(fortran_serde_f95 PUBLIC fortran_serde_f90)

# ../cdd-c generated ISO_C_BINDING module
fortran_serde_add_era_lib(fortran_serde_cdd_bind cdd "${FORTRAN_SERDE_F2003_FLAGS}"
  "${PROJECT_SOURCE_DIR}/generated/fortran_serde_c.f90"
)

# Eras 9..12 + Umbrella: Modern ISO_C_BINDING & TS-29113 CFI libraries
fortran_serde_add_era_lib(fortran_serde_f2003 f2003 "${FORTRAN_SERDE_F2003_FLAGS}"
  era/f2003/fortran_serde_f2003.f90
)
target_link_libraries(fortran_serde_f2003 PUBLIC fortran_serde_cdd_bind)

fortran_serde_add_era_lib(fortran_serde_f2008 f2008 "${FORTRAN_SERDE_F2008_FLAGS}"
  era/f2008/fortran_serde_f2008.f90
  era/f2008/fortran_serde_f2008_smod.f90
)
target_link_libraries(fortran_serde_f2008 PUBLIC fortran_serde_f2003)

fortran_serde_add_era_lib(fortran_serde_f2018 f2018 "${FORTRAN_SERDE_F2018_FLAGS}"
  era/f2018/fortran_serde_f2018.f90
)
target_link_libraries(fortran_serde_f2018 PUBLIC fortran_serde_f2008)

fortran_serde_add_era_lib(fortran_serde_f2023 f2023 "${FORTRAN_SERDE_F2023_FLAGS}"
  era/f2023/fortran_serde_f2023.f90
)
set_target_properties(fortran_serde_f2023 PROPERTIES Fortran_PREPROCESS ON)
target_link_libraries(fortran_serde_f2023 PUBLIC fortran_serde_f2018)
foreach(_f23_cap
    FORTRAN_SERDE_HAS_F2023_F_C_STRING
    FORTRAN_SERDE_HAS_F2023_C_F_STRPOINTER
    FORTRAN_SERDE_HAS_F2023_ENUMERATION_TYPE
    FORTRAN_SERDE_HAS_F2023_SIMPLE)
  if(${_f23_cap})
    target_compile_definitions(fortran_serde_f2023 PRIVATE ${_f23_cap}=1)
  endif()
endforeach()

# Top-level umbrella target (`fortran-serde`)
fortran_serde_add_era_lib(fortran-serde umbrella "${FORTRAN_SERDE_F2023_FLAGS}"
  fortran_serde.f90
)
add_library(fortran-serde::fortran-serde ALIAS fortran-serde)
target_link_libraries(fortran-serde PUBLIC fortran_serde_f2023)

# Installation, CMake Config Package & pkg-config metadata
install(DIRECTORY "${PROJECT_SOURCE_DIR}/include/"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)
install(DIRECTORY "${CMAKE_BINARY_DIR}/mod/"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/fortran-serde"
  FILES_MATCHING PATTERN "*.mod" PATTERN "*.smod"
)
install(TARGETS
  fortran_serde_c
  fortran_serde_f57 fortran_serde_f58 fortran_serde_f60
  fortran_serde_f62 fortran_serde_f66 fortran_serde_f77
  fortran_serde_f90 fortran_serde_f95
  fortran_serde_cdd_bind fortran_serde_f2003 fortran_serde_f2008
  fortran_serde_f2018 fortran_serde_f2023 fortran-serde
  ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
  RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
)

configure_package_config_file(
  "${PROJECT_SOURCE_DIR}/cmake/fortran-serde-config.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/fortran-serde-config.cmake"
  INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/fortran-serde"
)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/fortran-serde-config-version.cmake"
  VERSION "${PROJECT_VERSION}"
  COMPATIBILITY SameMajorVersion
)
configure_file(
  "${PROJECT_SOURCE_DIR}/cmake/fortran-serde.pc.in"
  "${CMAKE_CURRENT_BINARY_DIR}/fortran-serde.pc"
  @ONLY
)
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/fortran-serde-config.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/fortran-serde-config-version.cmake"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/fortran-serde"
)
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/fortran-serde.pc"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig"
)
