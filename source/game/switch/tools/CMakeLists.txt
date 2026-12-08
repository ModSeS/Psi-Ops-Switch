# Host-side xbe_recomp for the Psi-Ops Switch port.
# The Switch SDK's recompiler differs from the PC SDK's (x87 and FP codegen), so
# generated game C++ must come from this exact checkout.
cmake_minimum_required(VERSION 3.22)
project(xbe_recomp_switch_host LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SDK "" CACHE PATH "XboxXBE-Recomp Switch checkout")
if(NOT EXISTS "${SDK}/tools/recomp/main.cpp")
    message(FATAL_ERROR "Set -DSDK to the reference/xbe-sdk-switch checkout")
endif()

include(FetchContent)
set(ZYDIS_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(ZYDIS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ZYDIS_BUILD_DOXYGEN OFF CACHE BOOL "" FORCE)
FetchContent_Declare(zydis GIT_REPOSITORY https://github.com/zyantific/zydis.git GIT_TAG v4.1.1 GIT_SHALLOW TRUE)
FetchContent_Declare(tomlplusplus GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git GIT_TAG v3.4.0 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(zydis tomlplusplus)

file(GLOB SRC CONFIGURE_DEPENDS "${SDK}/tools/recomp/*.cpp")
add_executable(xbe_recomp ${SRC})
target_include_directories(xbe_recomp PRIVATE "${SDK}/runtime" "${SDK}/tools/recomp")
target_link_libraries(xbe_recomp PRIVATE Zydis tomlplusplus::tomlplusplus)
target_compile_definitions(xbe_recomp PRIVATE _CRT_SECURE_NO_WARNINGS)
