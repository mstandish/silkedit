// Reading and writing Silksong saves and silkedit's backups. File format: see lib/silkedit/savegame/packer.rb.
#pragma once

#include "engine.h"

#include <QByteArray>
#include <QDateTime>
#include <QString>

#include <stdexcept>

namespace SaveFile
{
struct Error : std::runtime_error {
    explicit Error(const QString &message)
        : std::runtime_error(message.toStdString())
    {
    }
};

struct Backup {
    QString path;
    QString name; // the number or the custom name
    bool named;
    QDateTime date;
};

// Turns the bytes of a .dat file into JSON text, and back. unpack throws Error on anything that is not a save.
QByteArray unpack(const QByteArray &file);
QByteArray pack(const QByteArray &json);

Engine::Json parse(const QByteArray &json);

QByteArray read(const QString &path);
// Replaces the file in one step, so an interrupted write leaves the old save in place
void write(const QString &path, const QByteArray &bytes);

// The folder with the user<N>.dat files, or an empty string when there is none. SILKEDIT_SAVES overrides the parent
// folder, as it does for container/silkedit.
QString saveFolder();
QString slotPath(int slot);

// Backups go where container/silkedit keeps them, so the command line and this app see the same ones
QString backupFolder();
QList<Backup> backups(int slot);
// Copies the slot's .dat to the next numbered backup, keeping the newest 5. With a name, writes a named backup, which
// is never removed automatically.
void backup(int slot, const QString &name = {});

bool gameRunning();
}
