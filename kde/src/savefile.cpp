#include "savefile.h"

#include <KLocalizedString>

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>

#include <openssl/evp.h>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

namespace SaveFile
{
namespace
{
// The start of a .NET BinaryFormatter stream holding one string
const QByteArray s_header = QByteArray::fromHex("0001000000ffffffff01000000000000000601000000");
constexpr char s_end = 0x0b;
// Same value as aes_key in lib/silkedit/config/savegame.yaml. The game has it built in.
const QByteArray s_key = "UKu52ePUBwetZ9wNX88o54dnfKRu0T1l"_ba;
constexpr int s_maxBackups = 5;

QByteArray crypt(const QByteArray &input, bool encrypt)
{
    const std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> ctx(EVP_CIPHER_CTX_new(), &EVP_CIPHER_CTX_free);
    const auto bytes = [](const QByteArray &data) {
        return reinterpret_cast<const unsigned char *>(data.constData());
    };
    QByteArray output(input.size() + 32, Qt::Uninitialized);
    auto *out = reinterpret_cast<unsigned char *>(output.data());
    int length = 0;
    int last = 0;
    if (!ctx || !EVP_CipherInit_ex(ctx.get(), EVP_aes_256_ecb(), nullptr, bytes(s_key), nullptr, encrypt)
        || !EVP_CipherUpdate(ctx.get(), out, &length, bytes(input), int(input.size())) || !EVP_CipherFinal_ex(ctx.get(), out + length, &last)) {
        throw Error(encrypt ? i18n("The save could not be encrypted.") : i18n("The file is damaged or is not a Silksong save."));
    }
    output.truncate(length + last);
    return output;
}
}

QByteArray unpack(const QByteArray &file)
{
    qsizetype start = s_header.size();
    if (!file.startsWith(s_header) || file.size() < start + 2) {
        throw Error(i18n("The file is not a Silksong save."));
    }
    // Skip the length, stored 7 bits to a byte with the high bit set on all but the last
    while (start < file.size() && (uchar(file[start]) & 0x80)) {
        ++start;
    }
    ++start;
    const auto decoded = QByteArray::fromBase64Encoding(file.sliced(std::min(start, file.size() - 1)).chopped(1), QByteArray::AbortOnBase64DecodingErrors);
    if (!decoded) {
        throw Error(i18n("The file is damaged or is not a Silksong save."));
    }
    return crypt(*decoded, false);
}

QByteArray pack(const QByteArray &json)
{
    const QByteArray data = crypt(json, true).toBase64();
    QByteArray file = s_header;
    quint32 length = data.size();
    while (length >> 7) {
        file += char((length & 0x7f) | 0x80);
        length >>= 7;
    }
    file += char(length);
    return file + data + s_end;
}

Engine::Json parse(const QByteArray &json)
{
    Engine::Json save;
    try {
        save = Engine::Json::parse(json.begin(), json.end());
    } catch (const Engine::Json::exception &) {
        throw Error(i18n("The save does not contain valid data."));
    }
    if (!Engine::at(save, "playerData").is_object()) {
        throw Error(i18n("The save has no player data."));
    }
    if (save.contains("firstGeo") || save["playerData"].contains("firstGeo")) {
        throw Error(i18n("This is a Hollow Knight save. Only Silksong saves are supported."));
    }
    return save;
}

QByteArray read(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        throw Error(i18n("Could not read %1: %2", path, file.errorString()));
    }
    return file.readAll();
}

void write(const QString &path, const QByteArray &bytes)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        throw Error(i18n("Could not write %1: %2", path, file.errorString()));
    }
}

QString saveFolder()
{
    const QDir parent(qEnvironmentVariable("SILKEDIT_SAVES", QDir::homePath() + u"/.config/unity3d/Team Cherry/Hollow Knight Silksong"_s));
    static const QRegularExpression steamId(u"^\\d+$"_s);
    QString first;
    for (const QString &name : parent.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
        if (!steamId.match(name).hasMatch()) {
            continue;
        }
        const QDir folder(parent.filePath(name));
        if (first.isEmpty()) {
            first = folder.path();
        }
        // With several accounts, use one that has saves
        if (!folder.entryList({u"user?.dat"_s}, QDir::Files).isEmpty()) {
            return folder.path();
        }
    }
    return first;
}

QString slotPath(int slot)
{
    return saveFolder() + u"/user%1.dat"_s.arg(slot);
}

QString backupFolder()
{
    const QString state = qEnvironmentVariable("SILKEDIT_STATE", QDir::homePath() + u"/.local/share/silkedit"_s);
    return state + u"/tmp/silkedit/silksong"_s;
}

QList<Backup> backups(int slot)
{
    static const QRegularExpression numbered(u"^\\d+$"_s);
    const QString prefix = u"user%1.bak"_s.arg(slot);
    QList<Backup> found;
    for (const QFileInfo &file : QDir(backupFolder()).entryInfoList({prefix + u'*'}, QDir::Files)) {
        const QString suffix = file.fileName().sliced(prefix.size());
        if (numbered.match(suffix).hasMatch()) {
            found.append({file.filePath(), suffix, false, file.lastModified()});
        } else if (suffix.startsWith(u'.')) {
            found.append({file.filePath(), suffix.sliced(1), true, file.lastModified()});
        }
    }
    std::ranges::stable_sort(found, [](const Backup &a, const Backup &b) {
        // Backups made in the same moment are ordered by number
        return a.date != b.date ? a.date > b.date : a.name.toInt() > b.name.toInt();
    });
    return found;
}

void backup(int slot, const QString &name)
{
    if (!QDir().mkpath(backupFolder())) {
        throw Error(i18n("Could not create the backup folder %1.", backupFolder()));
    }
    const QString base = backupFolder() + u"/user%1.bak"_s.arg(slot);
    const QByteArray bytes = read(slotPath(slot));
    if (!name.isEmpty()) {
        if (name.contains(u'/')) {
            throw Error(i18n("Backup names cannot contain a slash."));
        }
        const QString path = base + u'.' + name;
        if (QFile::exists(path)) {
            throw Error(i18n("There is already a backup named %1.", name));
        }
        write(path, bytes);
        return;
    }
    QList<int> numbers;
    for (const Backup &existing : backups(slot)) {
        if (!existing.named) {
            numbers.append(existing.name.toInt());
        }
    }
    std::ranges::sort(numbers);
    write(base + QString::number(numbers.isEmpty() ? 0 : numbers.last() + 1), bytes);
    // Old backups are removed only once the new one is on disk
    while (numbers.size() >= s_maxBackups) {
        QFile::remove(base + QString::number(numbers.takeFirst()));
    }
}

bool gameRunning()
{
    // The same test as in container/silkedit. The path is the same for the Linux build and for Proton.
    static const QRegularExpression game(u"/Hollow Knight Silksong/Hollow Knight Silksong( |$)"_s);
    static const QRegularExpression pid(u"^\\d+$"_s);
    for (const QString &name : QDir(u"/proc"_s).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (!pid.match(name).hasMatch()) {
            continue;
        }
        QFile cmdline(u"/proc/%1/cmdline"_s.arg(name));
        if (cmdline.open(QIODevice::ReadOnly)) {
            const QString command = QString::fromLocal8Bit(cmdline.readAll().replace('\0', ' ')).trimmed();
            if (game.match(command).hasMatch()) {
                return true;
            }
        }
    }
    return false;
}
}
