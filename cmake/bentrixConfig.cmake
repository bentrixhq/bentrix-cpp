# find_package(bentrix): the target bentrix::bentrix, header-only.
include(CMakeFindDependencyMacro)
find_dependency(Threads)
include("${CMAKE_CURRENT_LIST_DIR}/bentrixTargets.cmake")
