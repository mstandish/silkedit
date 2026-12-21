import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.mstandish.silkedit

EditorPage {
    title: i18nc("@title", "Unsaved Changes")
    empty: Editor.changes.count === 0
    emptyText: i18n("No unsaved changes")

    pageActions: [
        Kirigami.Action {
            text: i18nc("@action:button", "Discard Changes")
            icon.name: "document-revert-symbolic"
            enabled: Editor.modified
            onTriggered: Editor.revert()
        }
    ]

    ListView {
        model: Editor.changes
        // The rows have their own controls, so none is marked as selected
        currentIndex: -1
        reuseItems: true
        delegate: QQC2.ItemDelegate {
            id: item
            required property var row
            width: ListView.view.width
            text: row.id
            hoverEnabled: false
            down: false
            contentItem: Kirigami.TitleSubtitle {
                textFormat: Text.PlainText
                title: item.row.id
                subtitle: i18nc("Old value, new value", "%1 \u2192 %2", item.row.before, item.row.after)
                wrapMode: Text.Wrap
            }
        }
    }
}
