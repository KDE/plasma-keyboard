# SPDX-FileCopyrightText: 2026 Aleix Pol <aleixpol@kde.org>
# SPDX-License-Identifier: BSD-2-Clause

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS QuickTest Test WaylandCompositor)
include(ECMAddTests)

ecm_add_test(inputenginetest.cpp
    TEST_NAME inputenginetest
    LINK_LIBRARIES
        plasma-keyboard-virtualkeyboard
        Qt::Gui
        Qt::Qml
        Qt::Test
)

ecm_add_test(matchstoretest.cpp
    TEST_NAME matchstoretest
    LINK_LIBRARIES
        plasma-keyboard-matchstore
        Qt::Test
)

ecm_add_test(textexpansionkcmtest.cpp
    ../kcm/text-expansion/textexpansionkcm.cpp
    ../kcm/text-expansion/textexpansionkcm.h
    ../kcm/text-expansion/textexpansionmodel.cpp
    ../kcm/text-expansion/textexpansionmodel.h
    TEST_NAME textexpansionkcmtest
    LINK_LIBRARIES
        plasma-keyboard-matchstore
        KF6::CoreAddons
        KF6::I18n
        KF6::KCMUtilsQuick
        Qt::Qml
        Qt::Test
)
target_include_directories(textexpansionkcmtest PRIVATE ${CMAKE_SOURCE_DIR}/kcm/text-expansion)

ecm_add_test(textexpansiontriggertest.cpp
    ../src/overlay/overlaytrigger.cpp
    ../src/overlay/overlaytrigger.h
    ../src/overlay/textexpansiontrigger.cpp
    ../src/overlay/textexpansiontrigger.h
    TEST_NAME textexpansiontriggertest
    LINK_LIBRARIES
        plasma-keyboard-matchstore
        KF6::CoreAddons
        KF6::I18n
        Qt::Gui
        Qt::Qml
        Qt::Test
)
target_include_directories(textexpansiontriggertest PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/overlay)
ecm_qt_declare_logging_category(textexpansiontriggertest
    HEADER logging.h
    IDENTIFIER "PlasmaKeyboard"
    CATEGORY_NAME "org.kde.plasma.keyboard"
    DESCRIPTION "Plasma Keyboard"
    DEFAULT_SEVERITY Warning
)

# These share the plasmakeyboardrc of Qt's test mode, so they must not run at the same time.
set_tests_properties(matchstoretest textexpansionkcmtest textexpansiontriggertest PROPERTIES RESOURCE_LOCK plasmakeyboardrc)

# Runs the QML tests of the text expansion settings module.
ecm_add_test(matcheditingtest.cpp
    TEST_NAME matcheditingtest
    LINK_LIBRARIES
        Qt::QuickTest
)
target_compile_definitions(matcheditingtest PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_SOURCE_DIR}/kcm/text-expansion/tests")
# The pages need no real display or GPU, which CI may not have.
set_tests_properties(matcheditingtest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

add_subdirectory(textcomposers)

file(GENERATE
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/mockinputmethodcompositor_config.h
    CONTENT "#pragma once\n#define PLASMA_KEYBOARD_BINARY_PATH \"$<TARGET_FILE:plasma-keyboard>\"\n"
)

ecm_add_test(mockinputmethodcompositor.cpp LINK_LIBRARIES
    KF6::ConfigCore
    PkgConfig::XKBCommon
    Qt::Core
    Qt::Gui
    Qt::GuiPrivate
    Qt::Test
    Qt::WaylandCompositor
    Wayland::Server
)

qt6_generate_wayland_protocol_server_sources(mockinputmethodcompositor
    FILES
        ${WaylandProtocols_DATADIR}/unstable/input-method/input-method-unstable-v1.xml
        ${Wayland_DATADIR}/wayland.xml
)
