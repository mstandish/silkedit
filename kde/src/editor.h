#pragma once

#include "engine.h"
#include "rowmodel.h"

#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

// The open save and everything the UI shows of it. Edits are made in memory and can be undone; only save() touches the
// file, and it makes a backup first.
class Editor : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QVariantList saveSlots READ slotList NOTIFY slotsChanged)
    Q_PROPERTY(QString saveFolder READ saveFolder NOTIFY slotsChanged)
    Q_PROPERTY(int slot READ slot NOTIFY slotChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY slotChanged)
    Q_PROPERTY(QString loadError READ loadError NOTIFY slotChanged)
    Q_PROPERTY(bool modified READ modified NOTIFY changed)
    Q_PROPERTY(QString undoText READ undoText NOTIFY changed)
    Q_PROPERTY(QString redoText READ redoText NOTIFY changed)
    Q_PROPERTY(QVariantMap summary READ summary NOTIFY changed)
    Q_PROPERTY(QVariantMap journalSummary READ journalSummary NOTIFY changed)

    Q_PROPERTY(RowModel *cheats READ cheats CONSTANT)
    Q_PROPERTY(RowModel *zones READ zones CONSTANT)
    Q_PROPERTY(RowModel *tools READ tools CONSTANT)
    Q_PROPERTY(RowModel *journal READ journal CONSTANT)
    Q_PROPERTY(RowModel *raw READ raw CONSTANT)
    Q_PROPERTY(RowModel *changes READ changes CONSTANT)
    Q_PROPERTY(RowModel *backups READ backups CONSTANT)

    Q_PROPERTY(QString cheatFilter MEMBER m_cheatFilter WRITE setCheatFilter NOTIFY filterChanged)
    Q_PROPERTY(QString zoneFilter MEMBER m_zoneFilter WRITE setZoneFilter NOTIFY filterChanged)
    Q_PROPERTY(QString journalFilter MEMBER m_journalFilter WRITE setJournalFilter NOTIFY filterChanged)
    Q_PROPERTY(QString journalStatus MEMBER m_journalStatus WRITE setJournalStatus NOTIFY filterChanged)
    Q_PROPERTY(QString rawFilter MEMBER m_rawFilter WRITE setRawFilter NOTIFY filterChanged)
    // JSON pointer of the object or list the raw page shows
    Q_PROPERTY(QString rawPath MEMBER m_rawPath WRITE setRawPath NOTIFY filterChanged)
    Q_PROPERTY(QVariantList rawBreadcrumbs READ rawBreadcrumbs NOTIFY filterChanged)

public:
    explicit Editor(QObject *parent = nullptr);

    QVariantList slotList() const { return m_slots; }
    QString saveFolder() const;
    int slot() const { return m_slot; }
    bool loaded() const { return !m_save.is_null(); }
    QString loadError() const { return m_loadError; }
    bool modified() const { return m_text != m_savedText; }
    QString undoText() const { return m_undo.isEmpty() ? QString() : m_undo.last().text; }
    QString redoText() const { return m_redo.isEmpty() ? QString() : m_redo.last().text; }
    QVariantMap summary() const;
    QVariantMap journalSummary() const { return m_journalSummary; }

    RowModel *cheats() { return &m_cheats; }
    RowModel *zones() { return &m_zones; }
    RowModel *tools() { return &m_tools; }
    RowModel *journal() { return &m_journal; }
    RowModel *raw() { return &m_raw; }
    RowModel *changes() { return &m_changes; }
    RowModel *backups() { return &m_backups; }

    void setCheatFilter(const QString &filter);
    void setZoneFilter(const QString &filter);
    void setJournalFilter(const QString &filter);
    void setJournalStatus(const QString &status);
    void setRawFilter(const QString &filter);
    void setRawPath(const QString &path);
    QVariantList rawBreadcrumbs() const;

    // Reads the slot list again
    Q_INVOKABLE void refreshSlots();
    // Opens a slot and drops all unsaved changes and undo history
    Q_INVOKABLE void open(int slot);
    // Opens the slot again when the game has written the file since, unless there are unsaved changes
    Q_INVOKABLE void reloadIfChanged();
    // Why saving now could lose data: "running", "changed", or empty when it is safe
    Q_INVOKABLE QString saveRisk() const;
    Q_INVOKABLE bool save();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void revert();

    Q_INVOKABLE void setNumber(const QString &key, int value);
    Q_INVOKABLE void setMasks(int value);
    Q_INVOKABLE void applyCheat(const QString &name, const QString &title);
    // Requirements the save does not meet for a zone: actTooLow, minAct, act, soft and hard
    Q_INVOKABLE QVariantMap zoneProblems(const QString &slug) const;
    Q_INVOKABLE void zoneTo(const QString &slug, const QString &title, bool applyRequirements);
    Q_INVOKABLE void setToolActive(const QString &tool, const QString &title, bool active);
    Q_INVOKABLE void setKills(const QString &enemy, const QString &title, int kills);
    Q_INVOKABLE void completeJournal(bool addUnseen, bool includeFixed);

    // The text to edit for a value: plain for a string, JSON for anything else
    Q_INVOKABLE QString rawText(const QString &pointer) const;
    // Replaces a value from edited text. Returns an error message, or an empty string on success.
    Q_INVOKABLE QString setRawText(const QString &pointer, const QString &text);

    Q_INVOKABLE void refreshBackups();
    Q_INVOKABLE bool createBackup(const QString &name);
    // Loads a backup as an unsaved change, so it can be looked at and undone
    Q_INVOKABLE void restoreBackup(const QString &path, const QString &title);

Q_SIGNALS:
    void slotsChanged();
    void slotChanged();
    void changed();
    void filterChanged();
    // Something went wrong that the user has to know about
    void failed(const QString &message);

private:
    struct Snapshot {
        QString text;
        std::string save;
    };

    // Runs an edit on a copy of the save and keeps the result, with an undo step, unless the edit reports a failure
    bool edit(const QString &text, const std::function<QString(Engine::Json &)> &change);
    void restore(QList<Snapshot> &from, QList<Snapshot> &to);
    void saveChanged();
    void updateCheats();
    void updateZones();
    void updateTools();
    void updateJournal();
    void updateRaw();
    void updateChanges();

    QVariantList m_slots;
    int m_slot = 0;
    QString m_loadError;
    Engine::Json m_save;
    // The save as text: now, and as it is on disk
    std::string m_text;
    std::string m_savedText;
    // The bytes of the file when it was read or written, to notice when the game has saved since
    QByteArray m_fileBytes;
    QList<Snapshot> m_undo;
    QList<Snapshot> m_redo;
    Engine::Json m_catalog;
    QVariantMap m_journalSummary;

    RowModel m_cheats;
    RowModel m_zones;
    RowModel m_tools;
    RowModel m_journal;
    RowModel m_raw;
    RowModel m_changes;
    RowModel m_backups;
    QString m_cheatFilter;
    QString m_zoneFilter;
    QString m_journalFilter;
    QString m_journalStatus = QStringLiteral("all");
    QString m_rawFilter;
    QString m_rawPath;
};
