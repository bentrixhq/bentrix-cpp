# Bentrix for C++: the client of a running Bentrix, header-only, as a CMake package.
#
#   find_package(bentrix REQUIRED)               # after `cmake --install`
#   target_link_libraries(my_agent PRIVATE bentrix::bentrix)
#
# or, from a checkout, add_subdirectory(sdk/cpp) and link the same target. `bentrix::bentrix` carries the include folder, C++17, the threads library and, on
# Windows, ws2_32. The test programs are CTest tests (`ctest`); the walk against a running Bentrix is an example, built with -DBENTRIX_BUILD_EXAMPLES=ON
# and never run by CTest.
cmake_minimum_required(VERSION 3.16)
project(bentrix VERSION 0.1.0 DESCRIPTION "Bentrix for C++: the client of a running Bentrix" LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(_bentrix_top ON)
else()
  set(_bentrix_top OFF)
endif()
option(BENTRIX_BUILD_TESTS "Build and register the SDK's own tests with CTest" ${_bentrix_top})
option(BENTRIX_BUILD_EXAMPLES "Build the walk example (it needs a running Bentrix to run)" OFF)

find_package(Threads REQUIRED)

add_library(bentrix INTERFACE)
add_library(bentrix::bentrix ALIAS bentrix)
target_compile_features(bentrix INTERFACE cxx_std_17)
target_include_directories(bentrix INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/mcp>
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include/bentrix>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(bentrix INTERFACE Threads::Threads)
if(WIN32)
  target_link_libraries(bentrix INTERFACE ws2_32)
endif()

# The headers a user includes: <bentrix/bentrix.hpp> (the whole client), or bentrix_mcp_generated.hpp (every capability), bentrix_bench.hpp (a workbench) and the builders on their own.
file(GLOB BENTRIX_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/mcp/*.hpp")
install(FILES ${BENTRIX_HEADERS} include/bentrix/bentrix.hpp DESTINATION include/bentrix)
install(TARGETS bentrix EXPORT bentrixTargets)
install(EXPORT bentrixTargets NAMESPACE bentrix:: DESTINATION lib/cmake/bentrix)
install(FILES cmake/bentrixConfig.cmake DESTINATION lib/cmake/bentrix)

if(BENTRIX_BUILD_TESTS)
  enable_testing()
  foreach(t copy discovery forecast names output records scenario umbrella)
    add_executable(bentrix_${t}_test mcp/${t}_test.cpp)
    target_link_libraries(bentrix_${t}_test PRIVATE bentrix::bentrix)
    if(MSVC)
      target_compile_options(bentrix_${t}_test PRIVATE /W4 /WX)
    else()
      target_compile_options(bentrix_${t}_test PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME ${t} COMMAND bentrix_${t}_test)
  endforeach()

  # **The discovery test's checks of a key for another computer run against a stand-in, and only against it.** Those checks were written for sdk/c/linkstub.c (the engine
  # library's two link doors, answering a fixed door and writing what it is told to BX_STUB_LOG), with the fake key `bxr_AAAA...`; a REAL libbentrix refuses that key
  # (`PairingRefused`). The test used to read whatever BENTRIX_FFI_DIR a developer had set, so what it tested changed with the machine. Here the stub is built beside the tests and
  # the test's own environment names it, which overrides the caller's variable for this one test; where the stub cannot be built (Windows, no C compiler) the variable is
  # emptied, and the test says its checks were not run - in neither case does a library of the machine's own get in. BENTRIX_FFI (the library as a FILE) is emptied too: the loader reads it
  # before the folder, so a developer's own file would shadow the stub.
  set(_bentrix_stub_source "${CMAKE_CURRENT_SOURCE_DIR}/../c/linkstub.c")
  set(_bentrix_stub_env "BENTRIX_FFI=;BENTRIX_FFI_DIR=")
  if(NOT WIN32 AND EXISTS "${_bentrix_stub_source}")
    include(CheckLanguage)
    check_language(C)
    if(CMAKE_C_COMPILER)
      enable_language(C)
      add_library(bentrix_linkstub SHARED "${_bentrix_stub_source}")
      set_target_properties(bentrix_linkstub PROPERTIES
        OUTPUT_NAME bentrix
        C_STANDARD 11
        POSITION_INDEPENDENT_CODE ON
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/linkstub")
      set(_bentrix_stub_env "BENTRIX_FFI=;BENTRIX_FFI_DIR=${CMAKE_CURRENT_BINARY_DIR}/linkstub;BX_STUB_LOG=${CMAKE_CURRENT_BINARY_DIR}/linkstub/log")
    endif()
  endif()
  set_tests_properties(discovery PROPERTIES ENVIRONMENT "${_bentrix_stub_env}")
endif()

if(BENTRIX_BUILD_EXAMPLES)
  add_executable(bentrix_walk mcp/walk.cpp)
  target_link_libraries(bentrix_walk PRIVATE bentrix::bentrix)
endif()
