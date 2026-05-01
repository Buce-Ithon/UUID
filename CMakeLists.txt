cmake_minimum_required(VERSION 3.21)
project(uuid LANGUAGES CXX VERSION 1.0.0 DESCRIPTION "RFC 4122 UUID library")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Generate compile_commands.json for clangd / LSP, copy to source directory
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if (NOT CMAKE_GENERATOR MATCHES "Visual Studio")
    if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
        add_custom_target(
            CopyCompileCommands ALL
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_BINARY_DIR}/compile_commands.json
                ${CMAKE_SOURCE_DIR}/compile_commands.json
            DEPENDS ${CMAKE_BINARY_DIR}/compile_commands.json
            COMMENT "Copy compile_commands.json to the project source directory."
        )
    endif()
endif()

# Use GNU install directories (lib, bin, include)
include(GNUInstallDirs)

# ---- Library -----------------------------------------------------------

add_library(uuid STATIC
    src/uuid.cpp
    src/uuid_generate.cpp
    src/uuid_hash.cpp
    src/uuid_v1.cpp
    src/uuid_v3.cpp
    src/uuid_v4.cpp
    src/uuid_v5.cpp
)

target_include_directories(uuid PUBLIC include)

# ---- Tests -------------------------------------------------------------

enable_testing()

add_executable(uuid_test
    tests/uuid_test.cpp
)

target_link_libraries(uuid_test PRIVATE uuid)

add_test(NAME uuid_test COMMAND uuid_test)

# ---- CLI tool ----------------------------------------------------------

add_executable(uuid_cli
    app/main.cpp
)

target_link_libraries(uuid_cli PRIVATE uuid)

# ---- Install ------------------------------------------------------------

install(TARGETS uuid
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(TARGETS uuid_cli
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.h"
)
