import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.config as KConfig
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard
import io.github.mstandish.silkedit

Kirigami.ApplicationWindow {
    id: root

    property string currentPage: "OverviewPage"
    property alias saveAction: saveAction
    property alias undoAction: undoAction
    property alias redoAction: redoAction
    // What to do once unsaved changes are dealt with
    property var afterPrompt: null

    title: Editor.slot > 0 ? i18nc("@title:window", "Slot %1", Editor.slot) : i18nc("@title:window", "Silkedit")
    width: Kirigami.Units.gridUnit * 58
    height: Kirigami.Units.gridUnit * 38
    minimumWidth: Kirigami.Units.gridUnit * 18
    minimumHeight: Kirigami.Units.gridUnit * 18

    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.ToolBar
    pageStack.globalToolBar.showNavigationButtons: Kirigami.ApplicationHeaderStyle.NoNavigationButtons
    pageStack.initialPage: Qt.resolvedUrl("OverviewPage.qml")
    pageStack.columnView.columnResizeMode: Kirigami.ColumnView.SingleColumn

    function go(page: string): void {
        if (page !== currentPage) {
            currentPage = page;
            pageStack.replace(Qt.resolvedUrl(page + ".qml"));
        }
    }

    // Runs an action that drops the open save, after asking about unsaved changes
    function leaveSave(action): void {
        if (Editor.modified) {
            afterPrompt = action;
            unsavedDialog.open();
        } else {
            action();
        }
    }

    function requestSave(): void {
        const risk = Editor.saveRisk();
        if (risk.length > 0) {
            riskDialog.risk = risk;
            riskDialog.open();
        } else {
            finishSave();
        }
    }

    function finishSave(): void {
        const next = afterPrompt;
        afterPrompt = null;
        if (Editor.save() && next) {
            next();
        }
    }

    // The game may have saved while another window was in front
    onActiveChanged: {
        if (active) {
            Editor.reloadIfChanged();
        }
    }

    onClosing: close => {
        if (Editor.modified) {
            close.accepted = false;
            leaveSave(() => Qt.quit());
        }
    }

    KConfig.WindowStateSaver {
        configGroupName: "MainWindow"
    }

    Kirigami.Action {
        id: saveAction
        text: i18nc("@action:button", "Save")
        icon.name: "document-save-symbolic"
        shortcut: StandardKey.Save
        enabled: Editor.modified
        displayHint: Kirigami.DisplayHint.KeepVisible
        onTriggered: root.requestSave()
    }
    Kirigami.Action {
        id: undoAction
        text: i18nc("@action:button", "Undo")
        icon.name: "edit-undo-symbolic"
        tooltip: Editor.undoText.length > 0 ? i18nc("@info:tooltip", "Undo: %1", Editor.undoText) : text
        shortcut: StandardKey.Undo
        enabled: Editor.undoText.length > 0
        displayHint: Kirigami.DisplayHint.IconOnly
        onTriggered: Editor.undo()
    }
    Kirigami.Action {
        id: redoAction
        text: i18nc("@action:button", "Redo")
        icon.name: "edit-redo-symbolic"
        tooltip: Editor.redoText.length > 0 ? i18nc("@info:tooltip", "Redo: %1", Editor.redoText) : text
        shortcut: StandardKey.Redo
        enabled: Editor.redoText.length > 0
        displayHint: Kirigami.DisplayHint.IconOnly
        onTriggered: Editor.redo()
    }

    globalDrawer: Sidebar {
        app: root
    }

    Connections {
        target: Editor
        function onFailed(message: string): void {
            errorDialog.subtitle = message;
            errorDialog.open();
        }
    }

    Kirigami.PromptDialog {
        id: errorDialog
        title: i18nc("@title:window", "Change Not Made")
        dialogType: Kirigami.PromptDialog.Error
        standardButtons: Kirigami.Dialog.Ok
    }

    Kirigami.PromptDialog {
        id: unsavedDialog
        title: i18nc("@title:window", "Unsaved Changes")
        subtitle: i18n("Slot %1 has changes that are not saved yet.", Editor.slot)
        dialogType: Kirigami.PromptDialog.Warning
        standardButtons: Kirigami.Dialog.Save | Kirigami.Dialog.Discard | Kirigami.Dialog.Cancel
        onAccepted: root.requestSave()
        onDiscarded: {
            const next = root.afterPrompt;
            root.afterPrompt = null;
            close();
            next();
        }
        onRejected: root.afterPrompt = null
    }

    Kirigami.PromptDialog {
        id: riskDialog
        property string risk
        title: i18nc("@title:window", "Save Anyway?")
        subtitle: risk === "running"
            ? i18n("Silksong is running and can overwrite this save. Quit the game, or go back to its main menu, before saving.")
            : i18n("The save file was changed by another program since it was opened here. Saving replaces those changes. A backup of the file is kept.")
        dialogType: Kirigami.PromptDialog.Warning
        standardButtons: Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Reopen File")
                icon.name: "view-refresh-symbolic"
                visible: riskDialog.risk === "changed"
                onTriggered: {
                    riskDialog.close();
                    root.afterPrompt = null;
                    Editor.open(Editor.slot);
                }
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Save Anyway")
                icon.name: "document-save-symbolic"
                onTriggered: {
                    riskDialog.close();
                    root.finishSave();
                }
            }
        ]
        onRejected: root.afterPrompt = null
    }

    Component {
        id: aboutPage
        FormCard.AboutPage {}
    }

    function showAbout(): void {
        pageStack.pushDialogLayer(aboutPage, {}, {
            title: i18nc("@title:window", "About Silkedit"),
            width: Kirigami.Units.gridUnit * 30,
            height: Kirigami.Units.gridUnit * 30
        });
    }
}
