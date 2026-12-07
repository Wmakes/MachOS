cmake_minimum_required(VERSION 3.20)
project(MachOSLibcExamples LANGUAGES C CXX)
add_executable(mlibc-c c-smoke.c)
set_target_properties(mlibc-c PROPERTIES C_STANDARD 11)
add_executable(mlibc-cxx cxx-smoke.cpp)
set_target_properties(mlibc-cxx PROPERTIES CXX_STANDARD 20)
set_source_files_properties(c-smoke.c cxx-smoke.cpp PROPERTIES
    OBJECT_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/../../tools/machos_cc.py")
# The runtime libraries may be optimized; regression assertions must still run.
target_compile_options(mlibc-c PRIVATE -UNDEBUG)
target_compile_options(mlibc-cxx PRIVATE -UNDEBUG)
# The bootstrap wrappers inject static libraries. Track them explicitly so a
# sysdeps/runtime edit relinks these regressions even when their source is unchanged.
set(native_runtime "${MACHOS_SYSROOT}/usr/lib")
set_property(TARGET mlibc-c APPEND PROPERTY LINK_DEPENDS
    "${native_runtime}/crt1.o" "${native_runtime}/libc.a" "${native_runtime}/libm.a")
set_property(TARGET mlibc-cxx APPEND PROPERTY LINK_DEPENDS
    "${native_runtime}/crt1.o" "${native_runtime}/libc.a" "${native_runtime}/libm.a"
    "${native_runtime}/libc++.a" "${native_runtime}/libc++abi.a" "${native_runtime}/libunwind.a")
