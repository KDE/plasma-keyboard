# SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>
#
# SPDX-License-Identifier: BSD-2-Clause

add_library(plasma-keyboard-matchstore STATIC
    matchstore.cpp
    matchstore.h
)

set_target_properties(plasma-keyboard-matchstore PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(plasma-keyboard-matchstore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(plasma-keyboard-matchstore
    PUBLIC
        Qt::Core
        KF6::ConfigCore
)
