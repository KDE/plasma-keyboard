/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick
import QtTest
import "../ui"

Item {
    id: root
    width: 600
    height: 600

    property alias kcm: mockKcm

    QtObject {
        id: mockKcm
        property bool editorDirty: false
        property var matchesModel: mockModel
        property int depth: 1
        property int currentIndex: 0
        signal applyEditor()
    }

    QtObject {
        id: mockModel
        property var matches: []
        property int nextId: 1
        readonly property int count: matches.length
        property string saveError: ""

        function matchAt(row) {
            return matches[row];
        }

        function rowForId(id) {
            return matches.findIndex(match => match.id === id);
        }

        function addMatch(trigger, replacement) {
            trigger = trigger.trim();
            if (matches.some(match => match.trigger === trigger)) {
                return -1;
            }
            const id = nextId++;
            matches = [...matches, {id, trigger, replacement}];
            return id;
        }

        function updateMatch(row, trigger, replacement) {
            trigger = trigger.trim();
            if (matches.some((match, index) => index !== row && match.trigger === trigger)) {
                return false;
            }
            const updated = [...matches];
            updated[row] = {id: matches[row].id, trigger, replacement};
            matches = updated;
            return true;
        }
    }

    Component {
        id: pageComponent
        MatchPage {
            width: 600
            height: 600
        }
    }

    Component {
        id: saveMessageComponent
        SaveStateMessages {
            width: 600
        }
    }

    TestCase {
        name: "MatchEditing"
        when: windowShown

        function init() {
            mockKcm.editorDirty = false;
            mockModel.matches = [];
            mockModel.saveError = "";
        }

        function test_addAndApplyAgain() {
            const page = createTemporaryObject(pageComponent, root, {
                matchId: -1, originalTrigger: "", initialReplacement: ""
            });
            verify(!!page, "Component exists");
            const trigger = findChild(page, "triggerField");
            const replacement = findChild(page, "replacementField");
            verify(!!trigger, "Object exists");
            verify(!!replacement, "Object exists");

            trigger.text = " :email ";
            replacement.text = "hello@example.com";
            compare(mockKcm.editorDirty, true);
            compare(mockModel.count, 0);
            mockKcm.applyEditor();
            compare(mockKcm.editorDirty, false);
            compare(mockModel.count, 1);
            compare(mockModel.matchAt(0).trigger, ":email");

            replacement.text = "updated@example.com";
            compare(mockKcm.editorDirty, true);
            mockKcm.applyEditor();
            compare(mockKcm.editorDirty, false);
            compare(mockModel.count, 1);
            compare(mockModel.matchAt(0).replacement, "updated@example.com");
        }

        function test_invalidDraftAndCorrection() {
            mockModel.matches = [{id: 100, trigger: ":email", replacement: "existing"}];
            const page = createTemporaryObject(pageComponent, root, {
                matchId: -1, originalTrigger: "", initialReplacement: ""
            });
            verify(!!page, "Component exists");
            const trigger = findChild(page, "triggerField");
            const replacement = findChild(page, "replacementField");
            verify(!!trigger, "Object exists");
            verify(!!replacement, "Object exists");

            trigger.text = ":email";
            mockKcm.applyEditor();
            verify(page.errorMessage !== "");
            compare(mockKcm.editorDirty, true);
            replacement.text = "new value";
            compare(page.errorMessage, "");
            mockKcm.applyEditor();
            verify(page.errorMessage !== "");
            compare(mockModel.count, 1);

            trigger.text = ":other";
            compare(page.errorMessage, "");
            mockKcm.applyEditor();
            compare(mockKcm.editorDirty, false);
            compare(mockModel.count, 2);
        }

        function test_editIsDraftUntilApplied() {
            mockModel.matches = [{id: 100, trigger: ":one", replacement: "original"}];
            const page = createTemporaryObject(pageComponent, root, {
                matchId: 100, originalTrigger: ":one", initialReplacement: "original"
            });
            verify(!!page, "Component exists");
            const replacement = findChild(page, "replacementField");
            verify(!!replacement, "Object exists");
            replacement.text = "changed";
            compare(mockKcm.editorDirty, true);
            compare(mockModel.matchAt(0).replacement, "original");
            replacement.text = "original";
            compare(mockKcm.editorDirty, false);
            compare(mockModel.matchAt(0).replacement, "original");
        }

        function test_editAfterListChanges() {
            mockModel.matches = [
                {id: 100, trigger: ":first", replacement: "first"},
                {id: 101, trigger: ":second", replacement: "second"}
            ];
            const page = createTemporaryObject(pageComponent, root, {
                matchId: 101, originalTrigger: ":second", initialReplacement: "second"
            });
            verify(!!page, "Component exists");
            const replacement = findChild(page, "replacementField");
            verify(!!replacement, "Object exists");
            replacement.text = "updated";
            mockModel.matches = [mockModel.matchAt(1)];
            mockKcm.applyEditor();
            compare(mockKcm.editorDirty, false);
            compare(mockModel.matchAt(0).replacement, "updated");

            replacement.text = "another update";
            mockModel.matches = [];
            mockKcm.applyEditor();
            verify(page.errorMessage !== "");
            compare(mockKcm.editorDirty, true);
            compare(mockModel.count, 0);
        }

        function test_failedSaveIsShown() {
            const message = createTemporaryObject(saveMessageComponent, root);
            verify(!!message, "Component exists");
            compare(message.visible, false);

            mockModel.saveError = "Disk full";
            compare(message.visible, true);
            compare(message.text, "Disk full");
        }
    }
}
