import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.mstandish.silkedit

EditorPage {
    title: i18nc("@title", "Always-Active Tools")

    ListView {
        model: Editor.tools
        // The rows have their own controls, so none is marked as selected
        currentIndex: -1
        header: QQC2.Label {
            width: ListView.view.width
            padding: Kirigami.Units.largeSpacing
            visible: Editor.loaded
            wrapMode: Text.Wrap
            text: i18n("These tools work without being equipped on a crest.")
        }
        delegate: QQC2.SwitchDelegate {
            id: item
            required property var row
            width: ListView.view.width
            text: row.title
            // A tool that is on can always be turned off
            enabled: row.owned || row.active
            checked: row.active
            contentItem: Kirigami.TitleSubtitle {
                title: item.row.title
                subtitle: item.row.owned ? "" : i18n("Not obtained yet")
            }
            onToggled: {
                Editor.setToolActive(row.id, row.title, checked);
                checked = Qt.binding(() => item.row.active);
            }
        }
    }
}
