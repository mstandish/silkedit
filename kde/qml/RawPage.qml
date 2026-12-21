import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.mstandish.silkedit

EditorPage {
    id: page

    title: i18nc("@title", "All Values")
    empty: Editor.raw.count === 0
    emptyText: Editor.rawFilter.length > 0 ? i18n("Nothing found") : i18n("Nothing in here")

    titleDelegate: Kirigami.SearchField {
        Layout.fillWidth: true
        Layout.maximumWidth: Kirigami.Units.gridUnit * 20
        placeholderText: i18n("Search names in the whole save")
        text: Editor.rawFilter
        delaySearch: true
        autoAccept: true
        onAccepted: Editor.rawFilter = text
    }

    header: QQC2.ToolBar {
        visible: Editor.loaded
        contentItem: RowLayout {
            spacing: 0
            Repeater {
                model: Editor.rawFilter.length > 0 ? [] : Editor.rawBreadcrumbs
                delegate: RowLayout {
                    id: crumb
                    required property var modelData
                    required property int index
                    spacing: 0
                    Kirigami.Icon {
                        visible: crumb.index > 0
                        source: Qt.application.layoutDirection === Qt.RightToLeft ? "arrow-left-symbolic" : "arrow-right-symbolic"
                        implicitWidth: Kirigami.Units.iconSizes.small
                        implicitHeight: Kirigami.Units.iconSizes.small
                    }
                    QQC2.ToolButton {
                        text: crumb.modelData.label
                        onClicked: Editor.rawPath = crumb.modelData.path
                    }
                }
            }
            QQC2.Label {
                visible: Editor.rawFilter.length > 0
                Layout.leftMargin: Kirigami.Units.smallSpacing
                // The search stops at 300 matches
                text: Editor.raw.count >= 300 ? i18n("First 300 matches") : i18np("1 match", "%1 matches", Editor.raw.count)
            }
            Item {
                Layout.fillWidth: true
            }
            QQC2.ToolButton {
                visible: Editor.rawFilter.length === 0 && Editor.rawPath.length > 0
                text: i18nc("@action:button", "Edit as Text\u2026")
                icon.name: "document-edit-symbolic"
                onClicked: {
                    const crumbs = Editor.rawBreadcrumbs;
                    page.edit(Editor.rawPath, crumbs[crumbs.length - 1].label, "object");
                }
            }
        }
    }

    function edit(pointer: string, label: string, type: string): void {
        dialog.pointer = pointer;
        dialog.label = label;
        dialog.multiline = type === "object" || type === "list" || type === "null";
        dialog.error = "";
        const text = Editor.rawText(pointer);
        if (dialog.multiline) {
            area.text = text;
        } else {
            field.text = text;
        }
        dialog.open();
        (dialog.multiline ? area : field).forceActiveFocus();
        if (!dialog.multiline) {
            field.selectAll();
        }
    }

    Kirigami.Dialog {
        id: dialog
        property string pointer
        property string label
        property string error
        property bool multiline: false

        function apply(): void {
            error = Editor.setRawText(pointer, multiline ? area.text : field.text);
            if (error.length === 0) {
                close();
            }
        }

        title: i18nc("@title:window", "Edit %1", label)
        padding: Kirigami.Units.largeSpacing
        preferredWidth: Kirigami.Units.gridUnit * (multiline ? 36 : 22)
        standardButtons: Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                text: i18nc("@action:button", "Change")
                icon.name: "dialog-ok-apply-symbolic"
                onTriggered: dialog.apply()
            }
        ]

        ColumnLayout {
            Kirigami.InlineMessage {
                Layout.fillWidth: true
                type: Kirigami.MessageType.Error
                text: dialog.error
                visible: dialog.error.length > 0
            }
            QQC2.TextField {
                id: field
                Layout.fillWidth: true
                visible: !dialog.multiline
                Accessible.name: dialog.label
                onAccepted: dialog.apply()
            }
            QQC2.ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: Kirigami.Units.gridUnit * 20
                visible: dialog.multiline
                QQC2.TextArea {
                    id: area
                    Accessible.name: dialog.label
                    font: Kirigami.Theme.fixedWidthFont
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.NoWrap
                }
            }
        }
    }

    ListView {
        model: Editor.raw
        // The rows have their own controls, so none is marked as selected
        currentIndex: -1
        reuseItems: true
        delegate: QQC2.ItemDelegate {
            id: item
            required property var row
            readonly property bool isGroup: row.type === "object" || row.type === "list"
            width: ListView.view.width
            text: row.label
            Accessible.description: String(row.value)
            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing
                Kirigami.TitleSubtitle {
                    textFormat: Text.PlainText
                    Layout.fillWidth: true
                    title: item.row.label
                    subtitle: item.row.location
                }
                QQC2.Switch {
                    visible: item.row.type === "bool"
                    checked: item.row.value === true
                    Accessible.name: item.row.label
                    onToggled: {
                        Editor.setRawText(item.row.id, checked ? "true" : "false");
                        checked = Qt.binding(() => item.row.value === true);
                    }
                }
                QQC2.Label {
                    Layout.maximumWidth: item.width / 2
                    visible: item.row.type !== "bool"
                    text: item.row.value
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: item.isGroup ? Kirigami.Theme.disabledTextColor : Kirigami.Theme.textColor
                }
                Kirigami.Icon {
                    visible: item.isGroup
                    source: Qt.application.layoutDirection === Qt.RightToLeft ? "arrow-left-symbolic" : "arrow-right-symbolic"
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: Kirigami.Units.iconSizes.small
                }
            }
            onClicked: {
                if (isGroup) {
                    Editor.rawPath = row.id;
                } else if (row.type === "bool") {
                    Editor.setRawText(row.id, row.value ? "false" : "true");
                } else {
                    page.edit(row.id, row.label, row.type);
                }
            }
        }
    }
}
