import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.mstandish.silkedit

Kirigami.OverlayDrawer {
    id: drawer

    required property var app

    edge: Qt.application.layoutDirection === Qt.RightToLeft ? Qt.RightEdge : Qt.LeftEdge
    modal: !app.wideScreen
    drawerOpen: !modal
    onModalChanged: drawerOpen = !modal
    handleVisible: modal
    width: Kirigami.Units.gridUnit * 13

    leftPadding: 0
    rightPadding: 0
    topPadding: 0
    bottomPadding: 0

    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false

    contentItem: ColumnLayout {
        spacing: 0

        QQC2.ToolBar {
            Layout.fillWidth: true
            Layout.preferredHeight: drawer.app.pageStack.globalToolBar.preferredHeight

            contentItem: RowLayout {
                QQC2.ComboBox {
                    id: slotBox
                    Layout.fillWidth: true
                    Layout.leftMargin: Kirigami.Units.smallSpacing
                    Layout.rightMargin: Kirigami.Units.smallSpacing
                    Accessible.name: i18n("Save slot")
                    model: Editor.saveSlots
                    textRole: "title"
                    valueRole: "slot"
                    currentIndex: Editor.slot - 1
                    delegate: QQC2.ItemDelegate {
                        required property var modelData
                        required property int index
                        width: ListView.view?.width ?? 0
                        enabled: modelData.exists
                        highlighted: slotBox.highlightedIndex === index
                        text: modelData.title
                        contentItem: Kirigami.TitleSubtitle {
                            title: parent.modelData.title
                            subtitle: parent.modelData.subtitle
                            selected: parent.highlighted
                        }
                    }
                    popup.width: Kirigami.Units.gridUnit * 16
                    onActivated: index => {
                        const slot = index + 1;
                        // The box follows Editor.slot, also when the switch is cancelled
                        currentIndex = Qt.binding(() => Editor.slot - 1);
                        if (slot !== Editor.slot) {
                            drawer.app.leaveSave(() => Editor.open(slot));
                        }
                    }
                }
            }
        }

        QQC2.ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: list
                clip: true
                topMargin: Kirigami.Units.smallSpacing
                currentIndex: model.findIndex(entry => entry.page === drawer.app.currentPage)
                keyNavigationEnabled: true
                activeFocusOnTab: true
                model: [
                    { page: "OverviewPage", text: i18n("Overview"), icon: "documentinfo-symbolic" },
                    { page: "CheatsPage", text: i18n("Cheats"), icon: "games-solve-symbolic" },
                    { page: "TravelPage", text: i18n("Travel"), icon: "compass-symbolic" },
                    { page: "ToolsPage", text: i18n("Always-Active Tools"), icon: "configure-symbolic" },
                    { page: "JournalPage", text: i18n("Enemy Journal"), icon: "games-achievements-symbolic" },
                    { page: "RawPage", text: i18n("All Values"), icon: "view-list-tree-symbolic" },
                    { page: "ChangesPage", text: i18n("Unsaved Changes"), icon: "vcs-diff-symbolic" },
                    { page: "BackupsPage", text: i18n("Backups"), icon: "backup-symbolic" }
                ]
                delegate: QQC2.ItemDelegate {
                    id: entry
                    required property var modelData
                    readonly property int badge: modelData.page === "ChangesPage" ? Editor.changes.count : 0
                    width: ListView.view.width
                    text: modelData.text
                    icon.name: modelData.icon
                    highlighted: modelData.page === drawer.app.currentPage
                    contentItem: RowLayout {
                        spacing: Kirigami.Units.smallSpacing
                        Kirigami.Icon {
                            source: entry.icon.name
                            selected: entry.highlighted
                            implicitWidth: Kirigami.Units.iconSizes.smallMedium
                            implicitHeight: Kirigami.Units.iconSizes.smallMedium
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            text: entry.text
                            elide: Text.ElideRight
                            color: entry.highlighted ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
                        }
                        QQC2.Label {
                            visible: entry.badge > 0
                            text: entry.badge
                            font.bold: true
                            color: entry.highlighted ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
                        }
                    }
                    onClicked: {
                        drawer.app.go(modelData.page);
                        if (drawer.modal) {
                            drawer.close();
                        }
                    }
                }
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        QQC2.ItemDelegate {
            Layout.fillWidth: true
            text: i18nc("@action:button", "About Silkedit")
            icon.name: "help-about-symbolic"
            onClicked: drawer.app.showAbout()
        }
    }
}
