import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.mstandish.silkedit

EditorPage {
    id: page

    title: i18nc("@title", "Backups")
    needsSave: false
    empty: Editor.backups.count === 0
    emptyText: i18n("No backups yet")
    emptyExplanation: i18n("A backup is made each time a change is saved.")

    pageActions: [
        Kirigami.Action {
            text: i18nc("@action:button", "Create Backup\u2026")
            icon.name: "list-add-symbolic"
            enabled: Editor.loaded
            onTriggered: {
                nameField.clear();
                dialog.open();
                nameField.forceActiveFocus();
            }
        }
    ]

    Kirigami.PromptDialog {
        id: dialog
        title: i18nc("@title:window", "Create Backup")
        subtitle: i18n("Backs up the save file as it is on disk, without unsaved changes. Backups with a name are kept until they are deleted.")
        standardButtons: Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                id: createAction
                text: i18nc("@action:button", "Create Backup")
                enabled: nameField.text.trim().length > 0
                onTriggered: {
                    dialog.close();
                    Editor.createBackup(nameField.text.trim());
                }
            }
        ]
        QQC2.TextField {
            id: nameField
            placeholderText: i18n("Enter name")
            Accessible.name: i18n("Backup name")
            onAccepted: createAction.trigger()
        }
    }

    ListView {
        model: Editor.backups
        // The rows have their own controls, so none is marked as selected
        currentIndex: -1
        header: QQC2.Label {
            width: ListView.view.width
            padding: Kirigami.Units.largeSpacing
            visible: Editor.backups.count > 0
            wrapMode: Text.Wrap
            text: i18n("The newest 5 numbered backups of each slot are kept. A restored backup can be checked and undone before it is saved.")
        }
        delegate: QQC2.ItemDelegate {
            id: item
            required property var row
            width: ListView.view.width
            text: row.title
            hoverEnabled: false
            down: false
            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing
                Kirigami.TitleSubtitle {
                    textFormat: Text.PlainText
                    Layout.fillWidth: true
                    title: item.row.title
                    subtitle: item.row.date
                }
                QQC2.Button {
                    text: i18nc("@action:button", "Restore")
                    icon.name: "edit-undo-history-symbolic"
                    Accessible.name: i18nc("@action:button accessible", "Restore %1", item.row.title)
                    onClicked: Editor.restoreBackup(item.row.id, item.row.title)
                }
            }
        }
    }
}
