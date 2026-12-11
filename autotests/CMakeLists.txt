# SPDX-FileCopyrightText: 2026 Aleix Pol <aleixpol@kde.org>
# SPDX-License-Identifier: BSD-2-Clause

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Test WaylandCompositor)
include(ECMAddTests)

ecm_add_test(inputenginetest.cpp
    TEST_NAME inputenginetest
    LINK_LIBRARIES
        plasma-keyboard-virtualkeyboard
        Qt::Gui
        Qt::Qml
        Qt::Test
)

add_subdirectory(textcomposers)

file(GENERATE
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/mockinputmethodcompositor_config.h
    CONTENT "#pragma once\n#define PLASMA_KEYBOARD_BINARY_PATH \"$<TARGET_FILE:plasma-keyboard>\"\n"
)

add_library(mockcompositor STATIC mockcompositortest.cpp mockcompositortest.h mockcompositor.h)
target_include_directories(mockcompositor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(mockcompositor PUBLIC
    KF6::ConfigCore
    Qt::DBus
    PkgConfig::XKBCommon
    Qt::Core
    Qt::Gui
    Qt::GuiPrivate
    Qt::Test
    Qt::WaylandCompositor
    Wayland::Server
)

qt6_generate_wayland_protocol_server_sources(mockcompositor
    FILES
        ${WaylandProtocols_DATADIR}/unstable/input-method/input-method-unstable-v1.xml
        ${Wayland_DATADIR}/wayland.xml
        ${WaylandProtocols_DATADIR}/stable/xdg-shell/xdg-shell.xml
        ${CMAKE_CURRENT_SOURCE_DIR}/wlr-layer-shell-unstable-v1.xml
)

ecm_add_test(mockinputmethodcompositor.cpp LINK_LIBRARIES mockcompositor)

ecm_add_test(floatingkeyboardtest.cpp LINK_LIBRARIES mockcompositor)
if(PLASMA_KEYBOARD_LIBPINYIN_ENABLED)
    target_compile_definitions(floatingkeyboardtest PRIVATE HAVE_PINYIN_LAYOUT)
endif()
