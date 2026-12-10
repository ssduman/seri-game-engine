set(CMAKE_C_COMPILER gcc-15)
set(CMAKE_CXX_COMPILER g++-15)

get_filename_component(SERI_VCPKG_SCRIPTS_DIR "${CMAKE_PARENT_LIST_FILE}/../.." ABSOLUTE)
include("${SERI_VCPKG_SCRIPTS_DIR}/toolchains/linux.cmake")
