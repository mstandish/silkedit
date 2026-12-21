import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.mstandish.silkedit

EditorPage {
    id: page

    title: i18nc("@title", "Cheats")
    empty: Editor.cheats.count === 0

    titleDelegate: Kirigami.SearchField {
        Layout.fillWidth: true
        Layout.maximumWidth: Kirigami.Units.gridUnit * 20
        placeholderText: i18n("Search cheats")
        Component.onCompleted: text = Editor.cheatFilter
        onTextChanged: Editor.cheatFilter = text
    }

    ListView {
        model: Editor.cheats
        // The rows have their own controls, so none is marked as selected
        currentIndex: -1
        reuseItems: true
        section.property: "section"
        section.delegate: Kirigami.ListSectionHeader {
            required property string section
            width: ListView.view.width
            text: section
        }
        delegate: QQC2.ItemDelegate {
            id: item
            required property var row
            readonly property bool isToggle: row.state === "on" || row.state === "off"

            width: ListView.view.width
            text: row.title
            hoverEnabled: false
            down: false
            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing
                Kirigami.TitleSubtitle {
                    Layout.fillWidth: true
                    title: item.row.title
                    subtitle: item.row.description
                    wrapMode: Text.Wrap
                }
                QQC2.Switch {
                    visible: item.isToggle
                    checked: item.row.state === "on"
                    Accessible.name: item.row.title
                    onToggled: {
                        Editor.applyCheat(item.row.id, item.row.title);
                        checked = Qt.binding(() => item.row.state === "on");
                    }
                }
                Kirigami.Icon {
                    visible: item.row.state === "applied"
                    source: "checkmark-symbolic"
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                }
                QQC2.Label {
                    visible: item.row.state === "applied"
                    text: i18nc("The save already has what this cheat gives", "In save")
                }
                QQC2.Button {
                    visible: !item.isToggle && item.row.state !== "applied"
                    text: i18nc("@action:button", "Apply")
                    Accessible.name: i18nc("@action:button accessible", "Apply %1", item.row.title)
                    onClicked: Editor.applyCheat(item.row.id, item.row.title)
                }
            }
        }
    }
}
