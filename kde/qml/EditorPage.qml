import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import io.github.mstandish.silkedit

// The parts every page shares: undo, redo and save in the toolbar, and a message when no save is open
Kirigami.ScrollablePage {
    id: page

    property list<Kirigami.Action> pageActions
    property bool empty: false
    property string emptyText: i18n("Nothing found")
    property string emptyExplanation: ""

    // Backups can be restored when the save itself cannot be opened
    property bool needsSave: true

    // The main window. Not set yet while the page is being created.
    readonly property var app: QQC2.ApplicationWindow.window

    actions: app ? [...pageActions, app.undoAction, app.redoAction, app.saveAction] : pageActions

    Kirigami.PlaceholderMessage {
        parent: page
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 4
        visible: page.empty || (page.needsSave && !Editor.loaded)
        icon.name: Editor.loaded ? "edit-find" : "document-open"
        text: {
            if (Editor.loaded) {
                return page.emptyText;
            }
            return Editor.loadError.length > 0 ? i18n("The save could not be opened") : i18n("No save found");
        }
        explanation: {
            if (Editor.loaded) {
                return page.emptyExplanation;
            }
            if (Editor.loadError.length > 0) {
                return Editor.loadError;
            }
            return i18n("Start a game in Silksong first. Saves are looked for in ~/.config/unity3d/Team Cherry/Hollow Knight Silksong.");
        }
    }
}
