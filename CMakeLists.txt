cmake_minimum_required(VERSION 3.20)

project(dupefind
    VERSION 0.1.0
    DESCRIPTION "Find duplicate files by content"
    LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(DUPE_FIND_WERROR "Treat compiler warnings as errors" ON)
option(DUPE_FIND_SANITIZE "Enable ASan and UBSan" OFF)

add_library(dupefind_core STATIC
    src/cli.cpp
    src/hash.cpp
    src/report.cpp
    src/scanner.cpp)

target_include_directories(dupefind_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

target_compile_features(dupefind_core PUBLIC cxx_std_20)
target_compile_definitions(dupefind_core PUBLIC DUPE_FIND_VERSION="${PROJECT_VERSION}")

add_executable(dupefind src/main.cpp)
target_link_libraries(dupefind PRIVATE dupefind_core)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(DUPE_FIND_WARNINGS -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion)
    if(DUPE_FIND_WERROR)
        list(APPEND DUPE_FIND_WARNINGS -Werror)
    endif()
    target_compile_options(dupefind_core PRIVATE ${DUPE_FIND_WARNINGS})
    target_compile_options(dupefind PRIVATE ${DUPE_FIND_WARNINGS})

    if(DUPE_FIND_SANITIZE)
        set(DUPE_FIND_SAN_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_compile_options(dupefind_core PUBLIC ${DUPE_FIND_SAN_FLAGS})
        target_link_options(dupefind_core PUBLIC ${DUPE_FIND_SAN_FLAGS})
        target_compile_options(dupefind PRIVATE ${DUPE_FIND_SAN_FLAGS})
        target_link_options(dupefind PRIVATE ${DUPE_FIND_SAN_FLAGS})
    endif()
elseif(MSVC)
    target_compile_options(dupefind_core PRIVATE /W4 /permissive-)
    target_compile_options(dupefind PRIVATE /W4 /permissive-)
    if(DUPE_FIND_WERROR)
        target_compile_options(dupefind_core PRIVATE /WX)
        target_compile_options(dupefind PRIVATE /WX)
    endif()
endif()

if(BUILD_TESTING)
    add_executable(dupefind_tests
        tests/test_cli.cpp
        tests/test_hash.cpp
        tests/test_main.cpp
        tests/test_scanner.cpp)
    target_link_libraries(dupefind_tests PRIVATE dupefind_core)
    target_include_directories(dupefind_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(dupefind_tests PRIVATE ${DUPE_FIND_WARNINGS})
        if(DUPE_FIND_SANITIZE)
            target_compile_options(dupefind_tests PRIVATE ${DUPE_FIND_SAN_FLAGS})
            target_link_options(dupefind_tests PRIVATE ${DUPE_FIND_SAN_FLAGS})
        endif()
    elseif(MSVC)
        target_compile_options(dupefind_tests PRIVATE /W4 /permissive-)
    endif()
    add_test(NAME dupefind_tests COMMAND dupefind_tests)
endif()

install(TARGETS dupefind RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES include/dupefind/cli.hpp
              include/dupefind/hash.hpp
              include/dupefind/report.hpp
              include/dupefind/scanner.hpp
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/dupefind)
