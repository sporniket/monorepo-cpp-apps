# SPDX-License-Identifier: AGPL-3.0-or-later
# Copyright (C) 2026 David SPORN
# ---
# This is part of **txdos library by sporniket**.
# A collection of utilities for writing terminal-hosted applications.
# ---
enable_testing()

# ---
# test--io-error
# ---

# Define how to build the test suite
set(BINARY_TEXTUAL_DOCUMENT specs--textual-document)

# registers your cpp files from ../src
# e.g. : set(SOURCES TestRunner.cpp ../src/whatever.cpp)
set(SOURCES_TEXTUAL_DOCUMENT Specs--TextualDocument.cpp)

add_executable(${BINARY_TEXTUAL_DOCUMENT} ${SOURCES_TEXTUAL_DOCUMENT})
target_include_directories(${BINARY_TEXTUAL_DOCUMENT} PUBLIC
    ../../include
)

target_link_libraries(${BINARY_TEXTUAL_DOCUMENT} PRIVATE Catch2Main Catch2)

# ---
# Specify how to launch the test suite, and how to check that it pass
add_test(NAME run--${BINARY_TEXTUAL_DOCUMENT}
    COMMAND ${CMAKE_CURRENT_BINARY_DIR}/${BINARY_TEXTUAL_DOCUMENT}
    --success
    --colour-mode ansi
    --verbosity quiet
    #--list-reporters
    #--reporter Automake
    #--reporter compact
    --reporter console
    #--reporter JSON
    #--reporter JUnit
    #--reporter SonarQube
    #--reporter TAP
    #--reporter TeamCity
    #--reporter XML
)

# ---
# [your next test runner here]
# ---


# ---
# Create the custom task `verify--xxx` that MUST be invoked to run this test suite.
# i.e. `cmake --build <build_dir> -- verify--xxx`
add_custom_target(
    verify--textual-document COMMAND env CLICOLOR_FORCE=1 ${CMAKE_CTEST_COMMAND} --verbose
    DEPENDS
    ${BINARY_TEXTUAL_DOCUMENT}
)
