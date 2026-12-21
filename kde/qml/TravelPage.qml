import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.mstandish.silkedit

EditorPage {
    id: page

    title: i18nc("@title", "Travel")
    empty: Editor.zones.count === 0

    titleDelegate: Kirigami.SearchField {
        Layout.fillWidth: true
        Layout.maximumWidth: Kirigami.Units.gridUnit * 20
        placeholderText: i18n("Search spawn points")
        Component.onCompleted: text = Editor.zoneFilter
        onTextChanged: Editor.zoneFilter = text
    }

    function travel(row): void {
        const problems = Editor.zoneProblems(row.id);
        if (problems.hard.length === 0 && problems.soft.length === 0 && !problems.actTooLow) {
            Editor.zoneTo(row.id, row.title, false);
            return;
        }
        dialog.row = row;
        dialog.problems = problems;
        dialog.open();
    }

    Kirigami.PromptDialog {
        id: dialog
        property var row: ({})
        property var problems: ({ hard: [], soft: [] })
        readonly property bool blocked: problems.hard.length > 0

        title: i18nc("@title:window", "Travel to %1", row.title ?? "")
        dialogType: blocked ? Kirigami.PromptDialog.Error : Kirigami.PromptDialog.Warning
        preferredWidth: Kirigami.Units.gridUnit * 28
        subtitle: {
            const parts = [];
            if (blocked) {
                parts.push(i18n("Travelling here would cause errors in the game. The save does not meet these requirements:"));
                parts.push(problems.hard.join("\n"));
                return parts.join("\n\n");
            }
            if (problems.actTooLow) {
                parts.push(i18n("This place is normally reached in act %1. The save is in act %2.", problems.minAct, problems.act));
            }
            if (problems.soft.length > 0) {
                parts.push(i18n("Something here is not unlocked yet. It can be unlocked in the save as well:"));
                parts.push(problems.soft.join("\n"));
            }
            return parts.join("\n\n");
        }
        standardButtons: blocked ? Kirigami.Dialog.Close : Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                text: dialog.problems.soft.length > 0 ? i18nc("@action:button", "Travel Only") : i18nc("@action:button", "Travel Anyway")
                visible: !dialog.blocked
                onTriggered: {
                    dialog.close();
                    Editor.zoneTo(dialog.row.id, dialog.row.title, false);
                }
            },
            Kirigami.Action {
                text: i18nc("@action:button", "Unlock and Travel")
                visible: !dialog.blocked && dialog.problems.soft.length > 0
                onTriggered: {
                    dialog.close();
                    Editor.zoneTo(dialog.row.id, dialog.row.title, true);
                }
            }
        ]
    }

    ListView {
        model: Editor.zones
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
                    font.bold: item.row.current
                    wrapMode: Text.Wrap
                }
                QQC2.Label {
                    text: i18n("Act %1", item.row.minAct)
                }
                QQC2.Button {
                    Layout.preferredWidth: Kirigami.Units.gridUnit * 6
                    text: item.row.current ? i18nc("The spawn point in the save", "Current") : i18nc("@action:button", "Travel")
                    enabled: !item.row.current
                    Accessible.name: i18nc("@action:button accessible", "Travel to %1", item.row.title)
                    onClicked: page.travel(item.row)
                }
            }
        }
    }
}
