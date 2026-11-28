# @file CMakeLists.txt
# @brief Root CMake build configuration for fortran-serde across ISO C89 and
# all 12 FORTRAN / Fortran standards (1957 FORTRAN I .. Fortran 2023).
cmake_minimum_required(VERSION 3.20)

foreach(_pol CMP0077 CMP0091 CMP0135)
  if(POLICY ${_pol})
    cmake_policy(SET ${_pol} NEW)
  endif()
endforeach()
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)

if(APPLE)
  execute_process(
    COMMAND sw_vers -productVersion
    OUTPUT_VARIABLE _macos_host_ver
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
  string(REGEX MATCH "^[0-9]+\\.[0-9]+" _macos_maj_min "${_macos_host_ver}")
  if(_macos_maj_min AND (NOT CMAKE_OSX_DEPLOYMENT_TARGET OR CMAKE_OSX_DEPLOYMENT_TARGET VERSION_LESS "11.0"))
    set(CMAKE_OSX_DEPLOYMENT_TARGET "${_macos_maj_min}" CACHE STRING "Minimum macOS deployment version" FORCE)
  endif()
endif()

project(fortran-serde VERSION 0.1.0 LANGUAGES C Fortran)

if(APPLE)
  find_program(_fs_apple_libtool libtool HINTS /usr/bin)
  if(_fs_apple_libtool)
    set(CMAKE_C_ARCHIVE_CREATE
        "${_fs_apple_libtool} -static -no_warning_for_no_symbols -o <TARGET> <LINK_FLAGS> <OBJECTS>")
    set(CMAKE_C_ARCHIVE_FINISH "")
  endif()
endif()



list(PREPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")
include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(FetchContent)
include(FortranStandardsProbe)

option(FORTRAN_SERDE_BUILD_TESTS "Build C89 and 12-era Fortran test suites" ON)
option(FORTRAN_SERDE_BUILD_EXAMPLES "Build runnable multi-era Fortran examples" ON)
option(FORTRAN_SERDE_ENABLE_COVERAGE "Enable GCC/GFortran/Clang coverage instrumentation" OFF)
option(FORTRAN_SERDE_ENABLE_FORTRAN_COVERAGE "Enable Fortran-only coverage instrumentation on mixed Clang+GFortran hosts" OFF)
option(FORTRAN_SERDE_ENABLE_ASAN "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

# Default c-orm driver options (SQLite linked in-process; PG/MySQL/ODBC/Db2 dynamic/AST)
set(C_ORM_SQLITE "LINKED" CACHE STRING "Enable SQLite driver (LINKED, DYNAMIC, OFF)")
set(C_ORM_POSTGRESQL "DYNAMIC" CACHE STRING "Enable PostgreSQL driver")
set(C_ORM_MYSQL "DYNAMIC" CACHE STRING "Enable MySQL driver")
option(C_ORM_ENABLE_ODBC "Enable Generic ODBC 3.52 driver support" ON)
option(C_ORM_ENABLE_DB2 "Enable IBM Db2 CLI/ODBC driver support" ON)
option(C_ORM_ENABLE_COPYBOOK "Enable COBOL Copybook parser" OFF)
option(C_ORM_THREADING "Enable multi-threading" ON)

# Map sibling repositories when present on disk (falling back to GitHub FetchContent)
if(FORTRAN_SERDE_CDD_C_DIR AND EXISTS "${FORTRAN_SERDE_CDD_C_DIR}/CMakeLists.txt")
  set(FETCHCONTENT_SOURCE_DIR_CDD_C "${FORTRAN_SERDE_CDD_C_DIR}" CACHE PATH "" FORCE)
endif()
foreach(_sib_pair
    "CFS;../c-fs"
    "C89STRINGUTILS;../c89stringutils"
    "C_STR_SPAN;../c-str-span"
    "GREATEST;../greatest")
  list(GET _sib_pair 0 _fc_var)
  list(GET _sib_pair 1 _rel_dir)
  if(NOT DEFINED FETCHCONTENT_SOURCE_DIR_${_fc_var} AND
     EXISTS "${CMAKE_CURRENT_LIST_DIR}/${_rel_dir}")
    get_filename_component(_abs_sib "${CMAKE_CURRENT_LIST_DIR}/${_rel_dir}" ABSOLUTE)
    set(FETCHCONTENT_SOURCE_DIR_${_fc_var} "${_abs_sib}" CACHE PATH "")
  endif()
endforeach()

# Isolate instrumentation flags so third-party subprojects compile cleanly
set(_fs_saved_c_flags "${CMAKE_C_FLAGS}")
set(_fs_saved_fc_flags "${CMAKE_Fortran_FLAGS}")
set(_fs_saved_exe_flags "${CMAKE_EXE_LINKER_FLAGS}")
set(_fs_saved_shared_flags "${CMAKE_SHARED_LINKER_FLAGS}")
set(_fs_saved_osx_target "${CMAKE_OSX_DEPLOYMENT_TARGET}")
set(_fs_saved_build_testing "${BUILD_TESTING}")

set(BUILD_TESTING OFF)
set(C_ORM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(C_ORM_TESTING OFF CACHE BOOL "" FORCE)
set(C_ORM_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(C_ORM_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(C_CDD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(C_CDD_INSTALL OFF CACHE BOOL "" FORCE)
set(C_FS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(C_FS_BUILD_TESTING OFF CACHE BOOL "" FORCE)

if(FORTRAN_SERDE_C_ORM_DIR AND EXISTS "${FORTRAN_SERDE_C_ORM_DIR}/CMakeLists.txt")
  FetchContent_Declare(c_orm SOURCE_DIR "${FORTRAN_SERDE_C_ORM_DIR}")
else()
  FetchContent_Declare(
    c_orm
    GIT_REPOSITORY https://github.com/SamuelMarks/c-orm.git
    GIT_TAG master
  )
endif()
if(NOT TARGET c-orm)
  FetchContent_MakeAvailable(c_orm)
endif()

if(NOT TARGET c_cdd)
  if(FORTRAN_SERDE_CDD_C_DIR AND EXISTS "${FORTRAN_SERDE_CDD_C_DIR}/CMakeLists.txt")
    FetchContent_Declare(cdd_c SOURCE_DIR "${FORTRAN_SERDE_CDD_C_DIR}")
  else()
    FetchContent_Declare(
      cdd_c
      GIT_REPOSITORY https://github.com/SamuelMarks/cdd-c.git
      GIT_TAG master
    )
  endif()
  FetchContent_MakeAvailable(cdd_c)
endif()

if(TARGET c-orm)
  target_compile_definitions(c-orm PUBLIC C_ORM_TEST_ALLOCATOR=1)
endif()

# Strip -Werror (and GNU-unsupported -Wshorten-64-to-32) from third-party
# FetchContent targets so upstream warnings (e.g. glibc _FORTIFY_SOURCE
# -Wrestrict in cdd-c) never break Release builds, while fortran-serde itself
# enforces strict -Werror via FORTRAN_SERDE_C_STRICT_OPTIONS.
foreach(_fs_dep_tgt
    c89stringutils c89stringutils_compiler_flags
    c_str_span c_str_span_compiler_flags
    cfs cfs_build_flags
    c_cdd cdd-c c_cdd_internal_flags c_cdd_compiler_flags
    c-orm c-orm-async)
  if(TARGET ${_fs_dep_tgt})
    foreach(_fs_prop COMPILE_OPTIONS INTERFACE_COMPILE_OPTIONS)
      get_target_property(_fs_opts ${_fs_dep_tgt} ${_fs_prop})
      if(_fs_opts)
        list(REMOVE_ITEM _fs_opts "-Werror")
        string(REPLACE ":-Werror;" ":;" _fs_opts "${_fs_opts}")
        string(REPLACE "-Werror;" "" _fs_opts "${_fs_opts}")
        string(REPLACE ";-Werror" "" _fs_opts "${_fs_opts}")
        string(REPLACE ":-Werror>" ":>" _fs_opts "${_fs_opts}")
        if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
          list(REMOVE_ITEM _fs_opts "-Wshorten-64-to-32")
          string(REPLACE ";-Wshorten-64-to-32" "" _fs_opts "${_fs_opts}")
          string(REPLACE "-Wshorten-64-to-32;" "" _fs_opts "${_fs_opts}")
        endif()
        set_target_properties(${_fs_dep_tgt} PROPERTIES ${_fs_prop} "${_fs_opts}")
      endif()
    endforeach()
  endif()
endforeach()

# Locate cdd-c source directory for internal serde/enum headers
set(FORTRAN_SERDE_CDD_SRC_ROOT "${FORTRAN_SERDE_CDD_C_DIR}")
if(NOT FORTRAN_SERDE_CDD_SRC_ROOT)
  FetchContent_GetProperties(cdd_c)
  if(cdd_c_SOURCE_DIR)
    set(FORTRAN_SERDE_CDD_SRC_ROOT "${cdd_c_SOURCE_DIR}")
  endif()
endif()

# Resolve greatest.h for C89 test suites
set(FORTRAN_SERDE_GREATEST_INCLUDE_DIR "")
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/../greatest/greatest.h")
  get_filename_component(FORTRAN_SERDE_GREATEST_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/../greatest" ABSOLUTE)
else()
  FetchContent_Declare(
    greatest
    GIT_REPOSITORY https://github.com/SamuelMarks/greatest.git
    GIT_TAG master
  )
  FetchContent_MakeAvailable(greatest)
  set(FORTRAN_SERDE_GREATEST_INCLUDE_DIR "${greatest_SOURCE_DIR}")
endif()

# Restore top-level flags after fetching dependencies
set(BUILD_TESTING "${_fs_saved_build_testing}")
set(CMAKE_C_FLAGS "${_fs_saved_c_flags}")
set(CMAKE_Fortran_FLAGS "${_fs_saved_fc_flags}")
set(CMAKE_EXE_LINKER_FLAGS "${_fs_saved_exe_flags}")
set(CMAKE_SHARED_LINKER_FLAGS "${_fs_saved_shared_flags}")
if(APPLE AND _fs_saved_osx_target)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "${_fs_saved_osx_target}" CACHE STRING "Minimum macOS deployment version" FORCE)
endif()

# Strict ISO C89 warning flags (zero -Wno-* suppressions)
if(MSVC)
  set(FORTRAN_SERDE_C_STRICT_OPTIONS /W4 /WX)
  if(NOT MSVC_VERSION LESS 1700)
    list(APPEND FORTRAN_SERDE_C_STRICT_OPTIONS /sdl)
  endif()
else()
  set(FORTRAN_SERDE_C_STRICT_OPTIONS
    -std=c90
    -pedantic
    -Wall
    -Wextra
    -Werror
    -Wdeclaration-after-statement
    -Wmissing-prototypes
    -Wstrict-prototypes
    -Wold-style-definition
    -Wconversion
    -Wsign-conversion
    -Wshadow
    -Wwrite-strings
    -Wcast-qual
    -Wformat=2
    -Wundef
  )
endif()

# Target-scoped coverage & sanitizer interface target (zero global flag pollution)
add_library(fortran_serde_instrumentation INTERFACE)
if(FORTRAN_SERDE_ENABLE_COVERAGE AND NOT MSVC)
  if(CMAKE_C_COMPILER_ID STREQUAL CMAKE_Fortran_COMPILER_ID OR FORTRAN_SERDE_HAS_COVERAGE_FLAG)
    target_compile_options(fortran_serde_instrumentation INTERFACE --coverage -O0 -g)
  else()
    target_compile_options(fortran_serde_instrumentation INTERFACE
      $<$<COMPILE_LANGUAGE:C>:--coverage -O0 -g>
    )
  endif()
  if(APPLE AND CMAKE_C_COMPILER_ID MATCHES "Clang")
    execute_process(
      COMMAND "${CMAKE_C_COMPILER}" -print-resource-dir
      OUTPUT_VARIABLE _clang_res_dir
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
    if(EXISTS "${_clang_res_dir}/lib/darwin/libclang_rt.profile_osx.a")
      target_link_libraries(fortran_serde_instrumentation INTERFACE
        "${_clang_res_dir}/lib/darwin/libclang_rt.profile_osx.a")
    endif()
    if(CMAKE_Fortran_COMPILER_ID STREQUAL "GNU" AND FORTRAN_SERDE_HAS_COVERAGE_FLAG)
      execute_process(
        COMMAND "${CMAKE_Fortran_COMPILER}" -print-file-name=libgcov.a
        OUTPUT_VARIABLE _gfc_libgcov
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
      )
      if(_gfc_libgcov AND EXISTS "${_gfc_libgcov}")
        target_link_libraries(fortran_serde_instrumentation INTERFACE "${_gfc_libgcov}")
      endif()
    endif()
  else()
    target_link_options(fortran_serde_instrumentation INTERFACE --coverage)
    target_link_libraries(fortran_serde_instrumentation INTERFACE --coverage)
  endif()
endif()

if(FORTRAN_SERDE_ENABLE_ASAN AND NOT MSVC)
  target_compile_options(fortran_serde_instrumentation INTERFACE
    $<$<COMPILE_LANGUAGE:C>:-fsanitize=address,undefined -fno-omit-frame-pointer -g>
  )
  if(NOT APPLE)
    target_compile_options(fortran_serde_instrumentation INTERFACE
      $<$<COMPILE_LANGUAGE:Fortran>:-fsanitize=address,undefined -fno-omit-frame-pointer -g>
    )
    target_link_options(fortran_serde_instrumentation INTERFACE -fsanitize=address,undefined)
  endif()
  if(APPLE AND CMAKE_C_COMPILER_ID MATCHES "Clang")
    execute_process(
      COMMAND "${CMAKE_C_COMPILER}" -print-resource-dir
      OUTPUT_VARIABLE _asan_res_dir
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
    )
    set(_asan_dar_dir "${_asan_res_dir}/lib/darwin")
    if(EXISTS "${_asan_dar_dir}/libclang_rt.asan_osx_dynamic.dylib")
      target_link_libraries(fortran_serde_instrumentation INTERFACE
        "${_asan_dar_dir}/libclang_rt.asan_osx_dynamic.dylib"
      )
      target_link_options(fortran_serde_instrumentation INTERFACE
        "LINKER:-rpath,${_asan_dar_dir}"
      )
    endif()
    if(EXISTS "${_asan_dar_dir}/libclang_rt.ubsan_osx_dynamic.dylib")
      target_link_libraries(fortran_serde_instrumentation INTERFACE
        "${_asan_dar_dir}/libclang_rt.ubsan_osx_dynamic.dylib"
      )
    endif()
  endif()
endif()

# Reproducible ../cdd-c binding regeneration target
add_custom_target(regen-ffi
  COMMAND "${CMAKE_CURRENT_LIST_DIR}/scripts/generate_bindings.sh"
  WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
  COMMENT "Regenerating Fortran ISO_C_BINDING interfaces via ../cdd-c"
  VERBATIM
)

# Modular subdirectories
add_subdirectory(src)
add_subdirectory(fortran)

if(BUILD_TESTING AND FORTRAN_SERDE_BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/tests/CMakeLists.txt")
  enable_testing()
  add_subdirectory(tests)
endif()

if(FORTRAN_SERDE_BUILD_EXAMPLES AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/examples/CMakeLists.txt")
  add_subdirectory(examples)
endif()
