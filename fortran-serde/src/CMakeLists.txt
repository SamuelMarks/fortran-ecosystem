# @file src/CMakeLists.txt
# @brief Builds the strict ISO C89 FFI library `fortran_serde_c` (`libfortran_serde`).

set(FORTRAN_SERDE_C_SOURCES
  fortran_serde_error.c
  fortran_serde_alloc.c
  fortran_serde_handles.c
  fortran_serde_strings.c
  fortran_serde_cfi_c89.c
  fortran_serde_json_parse.c
  fortran_serde_json_dom.c
  fortran_serde_json_rfc.c
  fortran_serde_struct_meta.c
  fortran_serde_struct_json.c
  fortran_serde_struct_patch_form.c
  fortran_serde_enum.c
  fortran_serde_sql_core.c
  fortran_serde_sql_scalar.c
  fortran_serde_sql_scalar_array.c
  fortran_serde_sql_struct.c
  fortran_serde_sql_struct_array.c
  fortran_serde_cfi.c
  fortran_serde_legacy.c
  fortran_serde_f77_bridge.c
)

add_library(fortran_serde_c ${FORTRAN_SERDE_C_SOURCES})
add_library(fortran-serde::fortran_serde_c ALIAS fortran_serde_c)
set_target_properties(fortran_serde_c PROPERTIES OUTPUT_NAME fortran_serde)

target_include_directories(fortran_serde_c
  PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_include_directories(fortran_serde_c SYSTEM PRIVATE
  ${FORTRAN_SERDE_CDD_SRC_ROOT}/include
  ${FORTRAN_SERDE_CDD_SRC_ROOT}/src
  $<TARGET_PROPERTY:c_cdd,INTERFACE_INCLUDE_DIRECTORIES>
  $<TARGET_PROPERTY:c-orm,INTERFACE_INCLUDE_DIRECTORIES>
)

if(FORTRAN_SERDE_HAS_CFI_HEADER AND FORTRAN_SERDE_CFI_INCLUDE_DIR)
  set(_fs_cfi_shim_dir "${CMAKE_BINARY_DIR}/cfi_include")
  file(MAKE_DIRECTORY "${_fs_cfi_shim_dir}")
  file(COPY "${FORTRAN_SERDE_CFI_INCLUDE_DIR}/ISO_Fortran_binding.h"
       DESTINATION "${_fs_cfi_shim_dir}")
  target_compile_definitions(fortran_serde_c PRIVATE FORTRAN_SERDE_HAS_CFI_HEADER=1)
  target_include_directories(fortran_serde_c SYSTEM PRIVATE "${_fs_cfi_shim_dir}")
elseif(FORTRAN_SERDE_HAS_CFI_HEADER)
  target_compile_definitions(fortran_serde_c PRIVATE FORTRAN_SERDE_HAS_CFI_HEADER=1)
endif()

if(FORTRAN_SERDE_LEGACY_INT_CHARLEN)
  target_compile_definitions(fortran_serde_c PUBLIC FORTRAN_SERDE_LEGACY_INT_CHARLEN=1)
endif()

if(BUILD_SHARED_LIBS)
  target_compile_definitions(fortran_serde_c
    PRIVATE FORTRAN_SERDE_BUILDING_LIBRARY=1
    PUBLIC FORTRAN_SERDE_SHARED=1
  )
endif()

target_compile_options(fortran_serde_c PRIVATE ${FORTRAN_SERDE_C_STRICT_OPTIONS})
target_link_libraries(fortran_serde_c
  PRIVATE c_cdd c-orm fortran_serde_instrumentation
)
if(FORTRAN_SERDE_HAS_CFI_HEADER)
  if(CMAKE_Fortran_IMPLICIT_LINK_DIRECTORIES)
    target_link_directories(fortran_serde_c PUBLIC ${CMAKE_Fortran_IMPLICIT_LINK_DIRECTORIES})
  endif()
  if(CMAKE_Fortran_IMPLICIT_LINK_LIBRARIES)
    target_link_libraries(fortran_serde_c PRIVATE ${CMAKE_Fortran_IMPLICIT_LINK_LIBRARIES})
  endif()
endif()
