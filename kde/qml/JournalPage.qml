import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.mstandish.silkedit

EditorPage {
    id: page

    title: i18nc("@title", "Enemy Journal")
    empty: Editor.journal.count === 0

    titleDelegate: Kirigami.SearchField {
        Layout.fillWidth: true
        Layout.maximumWidth: Kirigami.Units.gridUnit * 20
        placeholderText: i18n("Search enemies")
        Component.onCompleted: text = Editor.journalFilter
        onTextChanged: Editor.journalFilter = text
    }

    pageActions: [
        Kirigami.Action {
            text: i18nc("@action:button", "Complete\u2026")
            icon.name: "games-achievements-symbolic"
            enabled: Editor.loaded
            onTriggered: completeDialog.open()
        }
    ]

    header: QQC2.ToolBar {
        visible: Editor.loaded
        contentItem: RowLayout {
            QQC2.ComboBox {
                Accessible.name: i18n("Entries to show")
                textRole: "text"
                valueRole: "value"
                model: [
                    { value: "all", text: i18n("All entries") },
                    { value: "incomplete", text: i18n("Incomplete") },
                    { value: "unseen", text: i18n("Not encountered") },
                    { value: "complete", text: i18n("Complete") }
                ]
                Component.onCompleted: currentIndex = indexOfValue(Editor.journalStatus)
                onActivated: Editor.journalStatus = currentValue
            }
            Item {
                Layout.fillWidth: true
            }
            QQC2.Label {
                Layout.rightMargin: Kirigami.Units.smallSpacing
                text: i18n("%1 of %2 complete", Editor.journalSummary.complete, Editor.journalSummary.total)
            }
        }
    }

    Kirigami.PromptDialog {
        id: completeDialog
        title: i18nc("@title:window", "Complete Journal")
        subtitle: i18n("Raise the kills of every entry in the journal to the number it needs.")
        standardButtons: Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Complete")
                icon.name: "games-achievements-symbolic"
                onTriggered: {
                    completeDialog.close();
                    Editor.completeJournal(unseenBox.checked, fixedBox.checked);
                }
            }
        ]
        ColumnLayout {
            QQC2.CheckBox {
                id: unseenBox
                text: i18n("Add enemies not encountered yet")
            }
            QQC2.CheckBox {
                id: fixedBox
                text: i18n("Include enemies that do not respawn, such as bosses")
            }
        }
    }

    ListView {
        model: Editor.journal
        // The rows have their own controls, so none is marked as selected
        currentIndex: -1
        reuseItems: true
        delegate: QQC2.ItemDelegate {
            id: item
            required property var row
            width: ListView.view.width
            text: row.title
            hoverEnabled: false
            down: false
            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing
                Image {
                    Layout.preferredWidth: Kirigami.Units.iconSizes.huge
                    Layout.preferredHeight: Kirigami.Units.iconSizes.huge
                    source: item.row.image
                    sourceSize.width: Kirigami.Units.iconSizes.huge * 2
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    mipmap: true
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: i18nc("Journal number, enemy name", "%1. %2", item.row.position, item.row.title)
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        font: Kirigami.Theme.smallFont
                        text: {
                            const parts = [];
                            if (item.row.status === "unseen") {
                                parts.push(i18n("Not encountered"));
                            } else if (item.row.status === "complete") {
                                parts.push(i18n("Complete"));
                            } else {
                                parts.push(i18np("1 kill left", "%1 kills left", item.row.needed - item.row.kills));
                            }
                            if (!item.row.respawns) {
                                parts.push(i18n("does not respawn"));
                            }
                            if (item.row.origin.length > 0) {
                                parts.push(item.row.origin);
                            }
                            return parts.join(" \u00b7 ");
                        }
                        color: item.row.status === "complete" ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.neutralTextColor
                    }
                    QQC2.Label {
                        Layout.fillWidth: true
                        text: item.row.location
                        font: Kirigami.Theme.smallFont
                        wrapMode: Text.Wrap
                    }
                }
                QQC2.SpinBox {
                    from: 0
                    to: 99999
                    editable: true
                    value: item.row.kills
                    Accessible.name: i18n("Kills of %1", item.row.title)
                    onValueModified: {
                        Editor.setKills(item.row.id, item.row.title, value);
                        value = Qt.binding(() => item.row.kills);
                    }
                }
                QQC2.Label {
                    Layout.preferredWidth: Kirigami.Units.gridUnit * 2
                    text: i18nc("Kills out of the number needed", "/ %1", item.row.needed)
                }
            }
        }
    }
}
