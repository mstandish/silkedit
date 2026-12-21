import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard
import io.github.mstandish.silkedit

EditorPage {
    id: page

    title: i18nc("@title", "Overview")
    leftPadding: 0
    rightPadding: 0

    readonly property var summary: Editor.summary

    // A number in playerData. The limit grows to hold a value that is already past it.
    component NumberField: FormCard.FormSpinBoxDelegate {
        property string key
        property int limit
        from: 0
        to: Math.max(limit, page.summary[key] ?? 0)
        value: page.summary[key] ?? 0
        onValueModified: {
            Editor.setNumber(key, value);
            value = Qt.binding(() => page.summary[key] ?? 0);
        }
    }

    ColumnLayout {
        spacing: 0
        visible: Editor.loaded

        FormCard.FormHeader {
            title: i18nc("@title:group", "Save")
        }
        FormCard.FormCard {
            FormCard.FormTextDelegate {
                text: i18n("Progress")
                description: i18n("Act %1, %2% complete, %3 played", page.summary.act, page.summary.completionPercentage, page.summary.playTime)
            }
            FormCard.FormDelegateSeparator {}
            FormCard.FormTextDelegate {
                text: i18n("Mode")
                description: page.summary.mode
            }
            FormCard.FormDelegateSeparator {}
            FormCard.FormTextDelegate {
                text: i18n("Spawn point")
                description: i18nc("Marker in a scene", "%1 in %2", page.summary.respawnMarker, page.summary.respawnScene)
                descriptionItem.textFormat: Text.PlainText
            }
            FormCard.FormDelegateSeparator {}
            FormCard.FormTextDelegate {
                text: i18n("Last saved by the game")
                description: i18nc("Date, game version", "%1, version %2", page.summary.date, page.summary.version)
                descriptionItem.textFormat: Text.PlainText
            }
        }

        FormCard.FormHeader {
            title: i18nc("@title:group", "Money")
        }
        FormCard.FormCard {
            NumberField {
                label: i18n("Rosaries")
                key: "geo"
                limit: 999999
            }
            FormCard.FormDelegateSeparator {}
            NumberField {
                label: i18n("Shell shards")
                key: "ShellShards"
                limit: 400 + (page.summary.ToolPouchUpgrades ?? 0) * 100
            }
        }

        FormCard.FormHeader {
            title: i18nc("@title:group", "Health and Silk")
        }
        FormCard.FormCard {
            FormCard.FormSpinBoxDelegate {
                label: i18n("Masks")
                from: 1
                to: Math.max(10, page.summary.maxHealthBase ?? 0)
                value: page.summary.maxHealthBase ?? 1
                onValueModified: {
                    Editor.setMasks(value);
                    value = Qt.binding(() => page.summary.maxHealthBase ?? 1);
                }
            }
            FormCard.FormDelegateSeparator {}
            NumberField {
                label: i18n("Mask shards")
                key: "heartPieces"
                limit: 3
            }
            FormCard.FormDelegateSeparator {}
            NumberField {
                label: i18n("Silk")
                key: "silkMax"
                limit: 18
            }
            FormCard.FormDelegateSeparator {}
            NumberField {
                label: i18n("Spool fragments")
                key: "silkSpoolParts"
                limit: 1
            }
            FormCard.FormDelegateSeparator {}
            NumberField {
                label: i18n("Silk hearts")
                key: "silkRegenMax"
                limit: 3
            }
        }

        FormCard.FormHeader {
            title: i18nc("@title:group", "Upgrades")
        }
        FormCard.FormCard {
            Layout.bottomMargin: Kirigami.Units.gridUnit
            NumberField {
                label: i18n("Needle")
                key: "nailUpgrades"
                limit: 4
            }
            FormCard.FormDelegateSeparator {}
            NumberField {
                label: i18n("Tool pouch")
                key: "ToolPouchUpgrades"
                limit: 4
            }
            FormCard.FormDelegateSeparator {}
            NumberField {
                label: i18n("Crafting kit")
                key: "ToolKitUpgrades"
                limit: 4
            }
        }
    }
}
