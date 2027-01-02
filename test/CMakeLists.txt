#          Copyright Rein Halbersma 2019-2026.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          http://www.boost.org/LICENSE_1_0.txt)

add_library(ludi_geom_test_options INTERFACE)

# One fixed level for the tests, AVX2 and BMI2 included, so that every CI runner builds the same programs, where native
# would build what its own processor has. A cross build, a 32-bit MSVC one, and a caller whose flags name a level keep
# their own.
if(
    CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$"
    AND NOT CMAKE_CROSSCOMPILING
    AND NOT CMAKE_CXX_FLAGS MATCHES "[-/](march=|arch:)"
    AND (NOT MSVC OR CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
)
    set(LUDI_GEOM_TEST_ARCH_DEFAULT x86-64-v3)
else()
    set(LUDI_GEOM_TEST_ARCH_DEFAULT "")
endif()
set(LUDI_GEOM_TEST_ARCH "${LUDI_GEOM_TEST_ARCH_DEFAULT}" CACHE STRING "The tests' -march: x86-64-v3, which has AVX2 and BMI2 and is /arch:AVX2 to MSVC, on x86-64; x86-64 on a processor without them; empty for the compiler's own default")

set(cxx_compile_definitions
    BOOST_CONFIG_SUPPRESS_OUTDATED_MESSAGE  # https://github.com/boostorg/config/issues/207
    BOOST_ALL_NO_LIB
    BOOST_TEST_MAIN
    $<$<CXX_COMPILER_ID:MSVC>:
        _SCL_SECURE_NO_WARNINGS
    >
)

target_compile_definitions(
    ludi_geom_test_options INTERFACE
    ${cxx_compile_definitions}
)
target_link_libraries(
    ludi_geom_test_options INTERFACE
    ludi_geom_warnings
)
target_compile_options(
    ludi_geom_test_options INTERFACE
    $<$<AND:$<OR:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:GNU>>,$<BOOL:${LUDI_GEOM_TEST_ARCH}>>:-march=${LUDI_GEOM_TEST_ARCH}>
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<STREQUAL:${LUDI_GEOM_TEST_ARCH},x86-64-v3>>:/arch:AVX2>
)

# The game boards the tests run on are fixtures, not part of the installed interface.
target_include_directories(
    ludi_geom_test_options INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Each public header is compiled as its own translation unit (linked against
# the same warning flags as the unit tests), proving it is self-sufficient.
set(public_header_dir ${PROJECT_SOURCE_DIR}/include)
file(
    GLOB_RECURSE public_headers
    CONFIGURE_DEPENDS
    RELATIVE ${public_header_dir}
    ${public_header_dir}/ludi/geom/*.hpp
)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/header_self_sufficiency)

foreach(h ${public_headers})
    # The bit_board and fold headers belong to their own target, built only with LUDI_GEOM_BIT_BOARD.
    string(REGEX MATCH "bit_board|fold" bit_board_header ${h})
    if(bit_board_header AND NOT TARGET ludi::bit_board)
        continue()
    endif()
    string(REPLACE "/" "." header_test_id ${h})
    string(REGEX REPLACE "[.]hpp$" "" header_test_id ${header_test_id})
    set(header_test_source ${CMAKE_CURRENT_BINARY_DIR}/header_self_sufficiency/${header_test_id}.cpp)
    # An IWYU pragma because clang-tidy runs misc-include-cleaner over these
    # generated sources too, and the one include is by construction unused; a
    # trailing return type because modernize-use-trailing-return-type flags
    # "int main()".
    file(
        WRITE ${header_test_source}
        "#include <${h}> // IWYU pragma: keep\nauto main() -> int {}\n"
    )

    add_executable(header.${header_test_id} ${header_test_source})
    target_link_libraries(
        header.${header_test_id} PRIVATE
        ludi::geom
        $<$<BOOL:${bit_board_header}>:ludi::bit_board>
        ludi_geom_test_options
    )
    add_test(NAME header.${header_test_id} COMMAND header.${header_test_id})
endforeach()

if(NOT DEFINED Boost_USE_STATIC_LIBS)
    set(Boost_USE_STATIC_LIBS ON)
endif()

find_package(
    Boost CONFIG REQUIRED COMPONENTS
    unit_test_framework
)

set(current_source_dir ${CMAKE_CURRENT_SOURCE_DIR}/src)
file(
    GLOB_RECURSE targets
    CONFIGURE_DEPENDS
    RELATIVE ${current_source_dir}
    ${current_source_dir}/*.cpp
)

foreach(t ${targets})
    cmake_path(GET t PARENT_PATH target_path)
    cmake_path(GET t STEM target_name_we)
    string(REPLACE "/" "." target_id ${target_path}/${target_name_we})
    string(REGEX REPLACE "^[.]" "" target_id ${target_id})

    string(REGEX MATCH "bit_board|fold" bit_board_test ${t})
    if(bit_board_test AND NOT TARGET ludi::bit_board)
        continue()
    endif()

    add_executable(${target_id} src/${t})

    target_link_libraries(
        ${target_id} PRIVATE
        ludi::geom
        $<$<BOOL:${bit_board_test}>:ludi::bit_board>
        Boost::unit_test_framework
        ludi_geom_test_options
    )

    add_test(NAME ${target_id} COMMAND ${target_id} --log_level=all)
endforeach()
