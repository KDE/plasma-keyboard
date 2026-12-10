# SPDX-FileCopyrightText: 2024 Aleix Pol <aleixpol@kde.org>
# SPDX-License-Identifier: BSD-2-Clause

cmake_minimum_required(VERSION 3.16)

set(PROJECT_VERSION "6.8.80")

project(plasma-keyboard VERSION ${PROJECT_VERSION})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(PROJECT_DEP_VERSION "6.7.90")
set(QT_MIN_VERSION "6.11.0")
set(KF6_MIN_VERSION "6.30.0")

find_package(ECM ${KF6_MIN_VERSION} REQUIRED)
find_package(PkgConfig REQUIRED)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs) # Should be included first so its variables are available to other modules.

include(ECMDeprecationSettings)
include(ECMFindQmlModule)
include(ECMInstallIcons)
include(ECMQmlModule)
include(ECMFindQmlModule)
include(ECMQtDeclareLoggingCategory)
include(ECMSetupVersion)

include(FeatureSummary)

include(KDEClangFormat)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(KDEGitCommitHooks)

option(PLASMA_KEYBOARD_SOUNDS_ENABLED "Whether to enable sound effect support, requires GPLv3 compliance" ON)
option(PLASMA_KEYBOARD_VIBRATION_ENABLED "Whether to enable haptic feedback via vibrations, requires GPLv3 compliance" ON)
option(PLASMA_KEYBOARD_LIBPINYIN_ENABLED "Whether to enable Chinese pinyin input with libpinyin" ON)
option(PLASMA_KEYBOARD_LIBCHEWING_ENABLED "Whether to enable Chinese zhuyin input with libchewing" ON)
option(PLASMA_KEYBOARD_LIBHANGUL_ENABLED "Whether to enable Korean input with libhangul" ON)
option(PLASMA_KEYBOARD_ANTHY_ENABLED "Whether to enable Japanese input with anthy" ON)

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    WaylandClient
)

if(PLASMA_KEYBOARD_SOUNDS_ENABLED)
    find_package(Qt6Multimedia ${QT_MIN_VERSION} REQUIRED)
endif()

find_package(Qt6GuiPrivate ${QT_MIN_VERSION} REQUIRED NO_MODULE)
find_package(Qt6WaylandClientPrivate ${QT_MIN_VERSION} REQUIRED NO_MODULE)

find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS
    CoreAddons
    I18n
    KCMUtils
    Package
    Config
    Crash
    GuiAddons
)

find_package(PlasmaQuick ${PROJECT_DEP_VERSION} REQUIRED)
find_package(KEmoji 0.1 REQUIRED)
ecm_find_qmlmodule(org.kde.kemoji REQUIRED)

ecm_set_disabled_deprecation_versions(QT 6.11.0
    KF 6.29.0
)

ecm_setup_version(${PROJECT_VERSION} VARIABLE_PREFIX PLASMA_KEYBOARD VERSION_HEADER plasma_keyboard_version.h)

ecm_find_qmlmodule(org.kde.ki18n REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(XKBCommon REQUIRED IMPORTED_TARGET xkbcommon)
pkg_check_modules(XKBRegistry REQUIRED IMPORTED_TARGET xkbregistry)

find_package(Wayland 1.2 REQUIRED COMPONENTS Client)
find_package(QtWaylandScanner REQUIRED ${QT_MIN_VERSION})
find_package(WaylandProtocols 1.19 REQUIRED)
find_package(PlasmaWaylandProtocols REQUIRED)

if(PLASMA_KEYBOARD_LIBPINYIN_ENABLED)
    pkg_check_modules(LIBPINYIN REQUIRED IMPORTED_TARGET libpinyin)
    pkg_get_variable(LIBPINYIN_PKGDATADIR libpinyin pkgdatadir)
    set(PLASMA_KEYBOARD_LIBPINYIN_SYSTEM_DIR "${LIBPINYIN_PKGDATADIR}/data")
    if(NOT EXISTS "${PLASMA_KEYBOARD_LIBPINYIN_SYSTEM_DIR}")
        set(PLASMA_KEYBOARD_LIBPINYIN_SYSTEM_DIR "${LIBPINYIN_PKGDATADIR}")
    endif()
endif()

if(PLASMA_KEYBOARD_LIBCHEWING_ENABLED)
    pkg_check_modules(LIBCHEWING REQUIRED IMPORTED_TARGET chewing)
    pkg_get_variable(PLASMA_KEYBOARD_LIBCHEWING_DATADIR chewing datadir)
endif()

if(PLASMA_KEYBOARD_LIBHANGUL_ENABLED)
    pkg_check_modules(LIBHANGUL REQUIRED IMPORTED_TARGET libhangul)
endif()

if(PLASMA_KEYBOARD_ANTHY_ENABLED)
    # Prefer anthy-unicode and fallback to anthy
    pkg_check_modules(LIBANTHY QUIET IMPORTED_TARGET anthy-unicode)
    if(LIBANTHY_FOUND)
        set(PLASMA_KEYBOARD_ANTHY_UNICODE ON)
        find_library(LIBANTHYINPUT_UNICODE_LIBRARY NAMES anthyinput-unicode HINTS ${LIBANTHY_LIBRARY_DIRS})
        set(LIBANTHYINPUT_LIBRARY_FOUND ${LIBANTHYINPUT_UNICODE_LIBRARY})
        set(LIBANTHYINPUT_NAME libanthyinput-unicode)
    else()
        pkg_check_modules(LIBANTHY REQUIRED IMPORTED_TARGET anthy)
        set(PLASMA_KEYBOARD_ANTHY_UNICODE OFF)
        find_library(LIBANTHYINPUT_LIBRARY NAMES anthyinput HINTS ${LIBANTHY_LIBRARY_DIRS})
        set(LIBANTHYINPUT_LIBRARY_FOUND ${LIBANTHYINPUT_LIBRARY})
        set(LIBANTHYINPUT_NAME libanthyinput)
    endif()
    if(NOT LIBANTHYINPUT_LIBRARY_FOUND)
        message(FATAL_ERROR "${LIBANTHYINPUT_NAME} development files were not found")
    endif()
endif()

add_subdirectory(virtualkeyboard)
add_subdirectory(layouts)
add_subdirectory(kcm)
add_subdirectory(src)
if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()

ki18n_install(po)

file(GLOB_RECURSE ALL_CLANG_FORMAT_SOURCE_FILES *.cpp *.h *.c)
kde_clang_format(${ALL_CLANG_FORMAT_SOURCE_FILES})
kde_configure_git_pre_commit_hook(CHECKS CLANG_FORMAT)

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
