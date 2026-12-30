# SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
# SPDX-License-Identifier: BSD-2-Clause

add_library(plasma-keyboard-virtualkeyboard STATIC
    emojicontroller.cpp
    emojicontroller.h
    inputbackend.cpp
    inputbackend.h
    inputengine.cpp
    inputengine.h
    textcomposers/abstracttextcomposer.cpp
    textcomposers/abstracttextcomposer.h
    textcomposers/amharic/amharictextcomposer.cpp
    textcomposers/amharic/amharictextcomposer.h
    textcomposers/basictextcomposer.cpp
    textcomposers/basictextcomposer.h
    textcomposers/directtextcomposer.cpp
    textcomposers/directtextcomposer.h
    keyboardcontroller.cpp
    keyboardcontroller.h
    keyboardlayoutmetadata.cpp
    keyboardpackageresolver.cpp
    keyboardpackageresolver.h
    inmemoryinputbackend.cpp
    inmemoryinputbackend.h
    virtualkeyboardattached.cpp
    virtualkeyboardattached.h
    virtualkeyboardcontext.cpp
    virtualkeyboardcontext.h
    wordcandidatelistmodel.cpp
    wordcandidatelistmodel.h
)

target_include_directories(plasma-keyboard-virtualkeyboard
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/textcomposers
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/textcomposers/anthy
        ${CMAKE_CURRENT_SOURCE_DIR}/textcomposers/pinyin
        ${CMAKE_CURRENT_SOURCE_DIR}/textcomposers/hangul
        ${CMAKE_CURRENT_SOURCE_DIR}/textcomposers/zhuyin
        ${CMAKE_CURRENT_SOURCE_DIR}/textcomposers/amharic
        ${CMAKE_BINARY_DIR}
        ${CMAKE_BINARY_DIR}/src
)

target_link_libraries(plasma-keyboard-virtualkeyboard
    PUBLIC
        Qt::Core
        KEmoji::KEmoji
    PRIVATE
        KF6::CoreAddons
        KF6::GuiAddons
        KF6::Package
        Qt::Gui
        Qt::GuiPrivate
        Qt::Qml
        Qt::Quick
)

if(PLASMA_KEYBOARD_LIBPINYIN_ENABLED)
    target_sources(plasma-keyboard-virtualkeyboard PRIVATE
        textcomposers/pinyin/libpinyinadapter.cpp
        textcomposers/pinyin/libpinyinadapter.h
        textcomposers/pinyin/pinyintextcomposer.cpp
        textcomposers/pinyin/pinyintextcomposer.h
    )
    target_link_libraries(plasma-keyboard-virtualkeyboard PRIVATE PkgConfig::LIBPINYIN)
endif()

if(PLASMA_KEYBOARD_LIBCHEWING_ENABLED)
    target_sources(plasma-keyboard-virtualkeyboard PRIVATE
        textcomposers/zhuyin/libchewingadapter.cpp
        textcomposers/zhuyin/libchewingadapter.h
        textcomposers/zhuyin/zhuyintextcomposer.cpp
        textcomposers/zhuyin/zhuyintextcomposer.h
    )
    target_link_libraries(plasma-keyboard-virtualkeyboard PRIVATE PkgConfig::LIBCHEWING)
endif()

if(PLASMA_KEYBOARD_LIBHANGUL_ENABLED)
    target_sources(plasma-keyboard-virtualkeyboard PRIVATE
        textcomposers/hangul/hangultextcomposer.cpp
        textcomposers/hangul/hangultextcomposer.h
    )
    target_link_libraries(plasma-keyboard-virtualkeyboard PRIVATE PkgConfig::LIBHANGUL)
endif()

if(PLASMA_KEYBOARD_ANTHY_ENABLED)
    target_sources(plasma-keyboard-virtualkeyboard PRIVATE
        textcomposers/anthy/anthyadapter.cpp
        textcomposers/anthy/anthyadapter.h
        textcomposers/anthy/anthytextcomposer.cpp
        textcomposers/anthy/anthytextcomposer.h
    )
    target_link_libraries(plasma-keyboard-virtualkeyboard PRIVATE PkgConfig::LIBANTHY ${LIBANTHYINPUT_LIBRARY_FOUND})
    if(PLASMA_KEYBOARD_ANTHY_UNICODE)
        target_compile_definitions(plasma-keyboard-virtualkeyboard PRIVATE PLASMA_KEYBOARD_ANTHY_UNICODE)
    endif()
endif()

ecm_add_qml_module(plasma-keyboard-virtualkeyboard
    URI org.kde.plasma.keyboard.virtualkeyboard
    GENERATE_PLUGIN_SOURCE
    DEPENDENCIES
        QtQuick
        org.kde.kemoji
)

ecm_add_qml_module(keyboardvirtualkeyboardcomponents
    URI org.kde.plasma.keyboard.virtualkeyboard.components
    GENERATE_PLUGIN_SOURCE
    DEPENDENCIES
        QtQuick
        QtQuick.Controls
        org.kde.kirigami
        org.kde.kemoji
        org.kde.plasma.keyboard.virtualkeyboard
)

set_source_files_properties(
    components/BreezeConstants.qml
    components/keys/FlickKeyPrivate.qml
    PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

ecm_target_qml_sources(keyboardvirtualkeyboardcomponents SOURCES
    components/BreezeConstants.qml
    components/PopupBackground.qml
    components/AlternativeKeysPopup.qml
    components/CharacterPopup.qml
    components/FlickPreviewPopup.qml
    components/emoji/EmojiPicker.qml
    components/emoji/EmojiPickerDelegate.qml
    components/emoji/EmojiSearchFieldContent.qml
    components/emoji/EmojiSearchStrip.qml
    components/Keyboard.qml
    components/KeyboardNavigation.qml
    components/KeyboardStrip.qml
    components/KeyboardColumn.qml
    components/KeyboardLayoutDefinition.qml
    components/KeyboardLayoutLoader.qml
    components/KeyboardLayout.qml
    components/LanguagePopup.qml
    components/KeyboardRow.qml
    components/PreeditBubble.qml
    components/keys/ActionKey.qml
    components/keys/AbstractKey.qml
    components/keys/BackspaceKey.qml
    components/keys/ChangeLanguageKey.qml
    components/keys/DesktopSymbolKey.qml
    components/keys/DesktopTextKey.qml
    components/keys/EnterKey.qml
    components/keys/FillerKey.qml
    components/keys/FlickKey.qml
    components/keys/FlickKeyPrivate.qml
    components/keys/HideKeyboardKey.qml
    components/keys/InputModeKey.qml
    components/keys/Key.qml
    components/keys/KeyMouseArea.qml
    components/keys/KeysymKey.qml
    components/keys/NavigationHighlight.qml
    components/keys/ShiftKey.qml
    components/keys/SpaceKey.qml
    components/keys/SymbolModeKey.qml
)

target_link_libraries(keyboardvirtualkeyboardcomponents
    PRIVATE
        Qt::Qml
        Qt::Quick
)

ecm_finalize_qml_module(plasma-keyboard-virtualkeyboard)
ecm_finalize_qml_module(keyboardvirtualkeyboardcomponents)
