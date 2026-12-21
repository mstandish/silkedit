#include "editor.h"

#include "savefile.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QFile>
#include <QLocale>

#include <algorithm>

using namespace Qt::StringLiterals;
using Engine::at;
using Engine::Json;
using Engine::Status;

namespace
{
constexpr int s_slotCount = 4;
constexpr int s_maxUndo = 100;
constexpr int s_maxSearchResults = 300;

QString str(const std::string &text)
{
    return QString::fromStdString(text);
}

QString str(const Json &value)
{
    return value.is_string() ? str(value.get<std::string>()) : QString();
}

int number(const Json &value)
{
    return value.is_number() ? value.get<int>() : 0;
}

QString playTime(const Json &pd)
{
    const int minutes = number(at(pd, "playTime")) / 60;
    return i18nc("Play time, hours and minutes", "%1 h %2 min", minutes / 60, minutes % 60);
}

QString modeName(int mode)
{
    switch (mode) {
    case 0:
        return i18n("Standard");
    case 1:
        return i18n("Steel Soul");
    case 2:
        return i18n("Steel Soul (dead)");
    }
    return i18n("Unknown (%1)", mode);
}

bool matches(const QString &filter, std::initializer_list<QString> texts)
{
    return filter.isEmpty() || std::ranges::any_of(texts, [&](const QString &text) {
               return text.contains(filter, Qt::CaseInsensitive);
           });
}

// "station_bellshrine" to "Station bellshrine"
QString readable(QString slug)
{
    slug.replace(u'_', u' ');
    if (!slug.isEmpty()) {
        slug[0] = slug[0].toUpper();
    }
    return slug;
}

// What an entry of a list is called, from the fields the game identifies it by
QString entryName(const Json &entry)
{
    if (const QString name = str(at(entry, "Name")); !name.isEmpty()) {
        return name;
    }
    const QString scene = str(at(entry, "SceneName"));
    const QString id = str(at(entry, "ID"));
    return id.isEmpty() ? scene : i18nc("Scene, then object in it", "%1 / %2", scene, id);
}

QString typeName(const Json &value)
{
    return value.is_object() ? u"object"_s
        : value.is_array()   ? u"list"_s
        : value.is_boolean() ? u"bool"_s
        : value.is_number()  ? u"number"_s
        : value.is_string()  ? u"string"_s
                             : u"null"_s;
}

QString preview(const Json &value)
{
    if (value.is_object()) {
        return i18np("1 field", "%1 fields", int(value.size()));
    }
    if (value.is_array()) {
        return i18np("1 entry", "%1 entries", int(value.size()));
    }
    return value.is_string() ? str(value) : str(value.dump());
}

QVariantMap rawRow(const QString &pointer, const QString &label, const Json &value, const QString &location = {})
{
    return {
        {u"id"_s, pointer},
        {u"label"_s, label},
        {u"location"_s, location},
        {u"type"_s, typeName(value)},
        {u"value"_s, value.is_boolean() ? QVariant(value.get<bool>()) : QVariant(preview(value))},
    };
}

QString pointerTo(const QString &parent, QString key)
{
    return parent + u'/' + key.replace(u'~', u"~0"_s).replace(u'/', u"~1"_s);
}

// Calls visit(pointer, label, value) for the direct children of a value
template<typename Visit>
void forChildren(const Json &value, const QString &pointer, Visit visit)
{
    if (value.is_object()) {
        for (const auto &[key, child] : value.items()) {
            visit(pointerTo(pointer, str(key)), str(key), child);
        }
    } else if (value.is_array()) {
        int i = 0;
        for (const Json &child : value) {
            const QString name = entryName(child);
            visit(pointerTo(pointer, QString::number(i)), name.isEmpty() ? u"[%1]"_s.arg(i) : name, child);
            ++i;
        }
    }
}

void search(const Json &value, const QString &pointer, const QString &location, const QString &filter, QList<QVariantMap> &rows)
{
    forChildren(value, pointer, [&](const QString &childPointer, const QString &label, const Json &child) {
        if (rows.size() >= s_maxSearchResults) {
            return;
        }
        if (label.contains(filter, Qt::CaseInsensitive)) {
            rows.append(rawRow(childPointer, label, child, location));
        }
        search(child, childPointer, location.isEmpty() ? label : i18nc("Path in the save", "%1 > %2", location, label), filter, rows);
    });
}

const Json *resolve(const Json &save, const QString &pointer)
{
    try {
        const Json::json_pointer path(pointer.toStdString());
        return save.contains(path) ? &save.at(path) : nullptr;
    } catch (const Json::exception &) {
        return nullptr;
    }
}

void diff(const Json &before, const Json &after, const QString &path, QList<QVariantMap> &rows)
{
    if (Engine::equal(before, after)) {
        return;
    }
    const auto child = [&](const QString &name) {
        return path.isEmpty() ? name : i18nc("Path in the save", "%1 > %2", path, name);
    };
    if (before.is_object() && after.is_object()) {
        for (const auto &[key, value] : before.items()) {
            diff(value, at(after, key), child(str(key)), rows);
        }
        for (const auto &[key, value] : after.items()) {
            if (!before.contains(key)) {
                diff({}, value, child(str(key)), rows);
            }
        }
        return;
    }
    if (before.is_array() && after.is_array()) {
        // Entries with a name are matched by it, so that adding or removing one does not mark the rest as changed
        const auto named = [](const Json &list) {
            return std::ranges::all_of(list, [](const Json &entry) {
                return !entryName(entry).isEmpty();
            });
        };
        if (named(before) && named(after)) {
            QMultiHash<QString, const Json *> old;
            for (const Json &entry : before) {
                old.insert(entryName(entry), &entry);
            }
            for (const Json &entry : after) {
                const QString name = entryName(entry);
                const Json *match = nullptr;
                const auto [first, last] = old.equal_range(name);
                for (auto it = first; it != last; ++it) {
                    if (!match || Engine::equal(**it, entry)) {
                        match = *it;
                    }
                }
                if (match) {
                    old.remove(name, match);
                }
                diff(match ? *match : Json(), entry, child(name), rows);
            }
            for (const auto &[name, entry] : old.asKeyValueRange()) {
                diff(*entry, {}, child(name), rows);
            }
            return;
        }
    }
    const auto shown = [](const Json &value) {
        if (value.is_null()) {
            return i18nc("A value that is not in the save", "none");
        }
        return str(value.dump()).left(200);
    };
    rows.append({{u"id"_s, path}, {u"before"_s, shown(before)}, {u"after"_s, shown(after)}});
}

QString failure(Status status)
{
    switch (status) {
    case Status::Success:
        return {};
    case Status::FailedActCheck:
        return i18n("The save is in an earlier act than this needs.");
    case Status::FailedHardReqs:
        return i18n("The save does not meet the requirements. Applying this would cause errors in the game.");
    case Status::FailedSoftReqs:
        return i18n("The save does not meet the requirements.");
    case Status::NoFreeSlot:
        return i18n("All always-active slots are in use. Turn another tool off first.");
    case Status::AlreadyActive:
    case Status::NotActive:
    case Status::NotFound:
    case Status::NotSupported:
    case Status::NotOwned:
        break;
    }
    return i18n("The change could not be made (%1).", QString::fromLatin1(Engine::statusName(status)));
}

KConfigGroup stateGroup()
{
    return KSharedConfig::openStateConfig()->group(u"General"_s);
}
}

Editor::Editor(QObject *parent)
    : QObject(parent)
{
    QFile catalog(u":/gamedata/catalog.json"_s);
    if (catalog.open(QIODevice::ReadOnly)) {
        m_catalog = Json::parse(catalog.readAll().toStdString());
    }

    refreshSlots();
    int slot = stateGroup().readEntry("LastSlot", 0);
    const auto exists = [this](int candidate) {
        return candidate >= 1 && candidate <= s_slotCount && m_slots[candidate - 1].toMap().value(u"exists"_s).toBool();
    };
    for (int i = 1; i <= s_slotCount && !exists(slot); ++i) {
        slot = i;
    }
    if (exists(slot)) {
        open(slot);
    }
}

QString Editor::saveFolder() const
{
    return SaveFile::saveFolder();
}

void Editor::refreshSlots()
{
    m_slots.clear();
    const bool haveFolder = !SaveFile::saveFolder().isEmpty();
    for (int slot = 1; slot <= s_slotCount; ++slot) {
        QVariantMap row{{u"slot"_s, slot}, {u"title"_s, i18n("Slot %1", slot)}, {u"exists"_s, false}, {u"subtitle"_s, i18n("Empty")}};
        const QString path = SaveFile::slotPath(slot);
        if (haveFolder && QFile::exists(path)) {
            row[u"exists"_s] = true;
            try {
                const Json save = SaveFile::parse(SaveFile::unpack(SaveFile::read(path)));
                const Json &pd = save["playerData"];
                row[u"subtitle"_s] = i18nc("Act, completion, play time", "Act %1, %2%, %3", Engine::gameAct(save), number(at(pd, "completionPercentage")), playTime(pd));
            } catch (const std::exception &) {
                row[u"subtitle"_s] = i18n("Cannot be read");
            }
        }
        m_slots.append(row);
    }
    Q_EMIT slotsChanged();
}

void Editor::open(int slot)
{
    m_slot = slot;
    m_save = nullptr;
    m_text.clear();
    m_savedText.clear();
    m_fileBytes.clear();
    m_undo.clear();
    m_redo.clear();
    m_loadError.clear();
    m_rawPath.clear();
    try {
        const QByteArray bytes = SaveFile::read(SaveFile::slotPath(slot));
        m_fileBytes = bytes;
        m_save = SaveFile::parse(SaveFile::unpack(bytes));
        m_text = m_savedText = m_save.dump();
        stateGroup().writeEntry("LastSlot", slot);
    } catch (const std::exception &error) {
        m_loadError = QString::fromUtf8(error.what());
    }
    Q_EMIT slotChanged();
    Q_EMIT filterChanged();
    saveChanged();
    refreshBackups();
}

void Editor::reloadIfChanged()
{
    QFile file(SaveFile::slotPath(m_slot));
    if (m_slot > 0 && !modified() && file.open(QIODevice::ReadOnly) && file.readAll() != m_fileBytes) {
        open(m_slot);
        refreshSlots();
    }
}

QString Editor::saveRisk() const
{
    if (SaveFile::gameRunning()) {
        return u"running"_s;
    }
    QFile file(SaveFile::slotPath(m_slot));
    if (!file.open(QIODevice::ReadOnly) || file.readAll() != m_fileBytes) {
        return u"changed"_s;
    }
    return {};
}

bool Editor::save()
{
    if (!loaded()) {
        return false;
    }
    try {
        const QString path = SaveFile::slotPath(m_slot);
        if (QFile::exists(path)) {
            SaveFile::backup(m_slot);
        }
        const QByteArray bytes = SaveFile::pack(QByteArray::fromStdString(m_text));
        SaveFile::write(path, bytes);
        m_fileBytes = bytes;
        m_savedText = m_text;
    } catch (const std::exception &error) {
        Q_EMIT failed(QString::fromUtf8(error.what()));
        return false;
    }
    updateChanges();
    Q_EMIT changed();
    refreshSlots();
    refreshBackups();
    return true;
}

bool Editor::edit(const QString &text, const std::function<QString(Json &)> &change)
{
    if (!loaded()) {
        return false;
    }
    Json copy = m_save;
    QString error;
    try {
        error = change(copy);
    } catch (const std::exception &exception) {
        // A save that lacks something the engine counts on. The copy is dropped, so nothing is half changed.
        error = i18n("The save is not laid out as expected: %1", QString::fromUtf8(exception.what()));
    }
    if (!error.isEmpty()) {
        Q_EMIT failed(error);
        return false;
    }
    std::string newText = copy.dump();
    if (newText == m_text) {
        return true;
    }
    m_undo.append({text, std::move(m_text)});
    if (m_undo.size() > s_maxUndo) {
        m_undo.removeFirst();
    }
    m_redo.clear();
    m_save = std::move(copy);
    m_text = std::move(newText);
    saveChanged();
    return true;
}

void Editor::restore(QList<Snapshot> &from, QList<Snapshot> &to)
{
    if (from.isEmpty()) {
        return;
    }
    Snapshot snapshot = from.takeLast();
    to.append({snapshot.text, std::move(m_text)});
    m_text = std::move(snapshot.save);
    m_save = Json::parse(m_text);
    saveChanged();
}

void Editor::undo()
{
    restore(m_undo, m_redo);
}

void Editor::redo()
{
    restore(m_redo, m_undo);
}

void Editor::revert()
{
    if (m_savedText.empty()) {
        // Restored over a damaged save: go back to that
        open(m_slot);
        return;
    }
    edit(i18n("Discard Changes"), [this](Json &save) {
        save = Json::parse(m_savedText);
        return QString();
    });
}

void Editor::saveChanged()
{
    updateCheats();
    updateZones();
    updateTools();
    updateJournal();
    updateRaw();
    updateChanges();
    Q_EMIT changed();
}

QVariantMap Editor::summary() const
{
    const Json &pd = at(m_save, "playerData");
    QVariantMap map;
    for (const char *key : {"geo", "ShellShards", "health", "maxHealthBase", "maxHealth", "heartPieces", "silkMax", "silkRegenMax", "silkSpoolParts",
                            "nailUpgrades", "ToolPouchUpgrades", "ToolKitUpgrades", "permadeathMode", "completionPercentage"}) {
        map[QString::fromLatin1(key)] = number(at(pd, key));
    }
    map[u"act"_s] = loaded() ? Engine::gameAct(m_save) : 0;
    map[u"mode"_s] = modeName(number(at(pd, "permadeathMode")));
    map[u"playTime"_s] = playTime(pd);
    map[u"version"_s] = str(at(pd, "version"));
    map[u"date"_s] = str(at(pd, "date"));
    map[u"respawnScene"_s] = str(at(pd, "respawnScene"));
    map[u"respawnMarker"_s] = str(at(pd, "respawnMarkerName"));
    return map;
}

void Editor::setNumber(const QString &key, int value)
{
    edit(i18n("Change %1", key), [&](Json &save) {
        save["playerData"][key.toStdString()] = value;
        return QString();
    });
}

void Editor::setMasks(int value)
{
    edit(i18n("Change Masks"), [&](Json &save) {
        Json &pd = save["playerData"];
        pd["maxHealthBase"] = value;
        pd["maxHealth"] = value;
        pd["health"] = value;
        return QString();
    });
}

// --- Cheats ----------------------------------------------------------------------------------------------------------

void Editor::updateCheats()
{
    QList<QVariantMap> rows;
    if (loaded()) {
        for (const Json &group : at(m_catalog, "cheats")) {
            const QString section = str(group["group"]);
            for (const auto &[name, info] : group["cheats"].items()) {
                const QString title = str(info[0]);
                const QString description = str(info[1]);
                if (matches(m_cheatFilter, {title, description, str(name), section})) {
                    rows.append({{u"id"_s, str(name)},
                                 {u"section"_s, section},
                                 {u"title"_s, title},
                                 {u"description"_s, description},
                                 {u"state"_s, str(Engine::cheatState(m_save, name))}});
                }
            }
        }
    }
    m_cheats.setRows(rows);
}

void Editor::applyCheat(const QString &name, const QString &title)
{
    edit(title, [&](Json &save) {
        return failure(Engine::applyCheat(save, name.toStdString()));
    });
}

// --- Zones -----------------------------------------------------------------------------------------------------------

void Editor::updateZones()
{
    QList<QVariantMap> rows;
    if (loaded()) {
        const Json &pd = m_save["playerData"];
        for (const auto &[region, spawns] : Engine::gameData().zones.items()) {
            if (region.starts_with('_')) {
                continue;
            }
            const Json &regionName = at(at(m_catalog, "regions"), region);
            const QString section = regionName.is_string() ? str(regionName) : readable(str(region));
            for (const auto &[spawn, zone] : spawns.items()) {
                const QString slug = str(region) + u'.' + str(spawn);
                const Json &custom = at(at(m_catalog, "zones"), slug.toStdString());
                const QString title = custom.is_string() ? str(custom) : readable(str(spawn));
                const QString description = str(Engine::zoneDescription(zone));
                if (!matches(m_zoneFilter, {section, title, description, slug})) {
                    continue;
                }
                const Json &target = at(at(zone, "data"), "playerData");
                rows.append({{u"id"_s, slug},
                             {u"section"_s, section},
                             {u"title"_s, title},
                             {u"description"_s, description},
                             {u"minAct"_s, number(at(zone, "min_act"))},
                             {u"current"_s,
                              at(target, "respawnScene") == at(pd, "respawnScene") && at(target, "respawnMarkerName") == at(pd, "respawnMarkerName")}});
            }
        }
        std::ranges::stable_sort(rows, [](const QVariantMap &a, const QVariantMap &b) {
            return QString::localeAwareCompare(a[u"section"_s].toString(), b[u"section"_s].toString()) < 0;
        });
    }
    m_zones.setRows(rows);
}

QVariantMap Editor::zoneProblems(const QString &slug) const
{
    const Json *zone = Engine::findZone(slug.toStdString());
    if (!zone || !loaded()) {
        return {};
    }
    const auto list = [&](const char *reqs) {
        QStringList lines;
        for (const Engine::UnmetReq &req : Engine::unmetReqs(m_save, at(*zone, reqs))) {
            lines.append(req.actual.empty() ? i18nc("Requirement: path, value", "%1: needs %2", str(req.path), str(req.expected))
                                            : i18nc("Requirement: path, value, value", "%1: needs %2, save has %3", str(req.path), str(req.expected), str(req.actual)));
        }
        return lines;
    };
    const int act = Engine::gameAct(m_save);
    const int minAct = number(at(*zone, "min_act"));
    return {{u"act"_s, act}, {u"minAct"_s, minAct}, {u"actTooLow"_s, act < minAct}, {u"soft"_s, list("soft_reqs")}, {u"hard"_s, list("hard_reqs")}};
}

void Editor::zoneTo(const QString &slug, const QString &title, bool applyRequirements)
{
    edit(i18n("Travel to %1", title), [&](Json &save) {
        return failure(Engine::zoneTo(save, slug.toStdString(), false, applyRequirements ? Engine::SoftReqs::Apply : Engine::SoftReqs::Ignore));
    });
}

// --- Always-active tools ---------------------------------------------------------------------------------------------

void Editor::updateTools()
{
    QList<QVariantMap> rows;
    if (loaded()) {
        const std::vector<std::string> active = Engine::activeTools(m_save);
        const Json &supported = at(Engine::gameData().alwaysActive, "tools");
        const auto add = [&](const std::string &tool, const QString &title) {
            const bool isActive = std::ranges::find(active, tool) != active.end();
            rows.append({{u"id"_s, str(tool)}, {u"title"_s, title}, {u"active"_s, isActive}, {u"owned"_s, Engine::toolOwned(m_save, tool)}});
        };
        for (const auto &[tool, title] : supported.items()) {
            add(tool, str(title));
        }
        // Tools put there with --force or by the mod, so that they can be turned off
        for (const std::string &tool : active) {
            if (!supported.contains(tool)) {
                add(tool, str(tool));
            }
        }
        std::ranges::stable_sort(rows, [](const QVariantMap &a, const QVariantMap &b) {
            return QString::localeAwareCompare(a[u"title"_s].toString(), b[u"title"_s].toString()) < 0;
        });
    }
    m_tools.setRows(rows);
}

void Editor::setToolActive(const QString &tool, const QString &title, bool active)
{
    edit(active ? i18n("Turn On %1", title) : i18n("Turn Off %1", title), [&](Json &save) {
        return failure(active ? Engine::addTool(save, tool.toStdString(), false) : Engine::removeTool(save, tool.toStdString()));
    });
}

// --- Journal ---------------------------------------------------------------------------------------------------------

void Editor::updateJournal()
{
    QList<QVariantMap> rows;
    int complete = 0;
    int total = 0;
    if (loaded()) {
        for (const Json *enemy : Engine::knownEnemies()) {
            const QString name = str(enemy->at("Name"));
            const QString title = str(enemy->at("GameName"));
            const Json *record = Engine::journalRecord(m_save, name.toStdString());
            const int needed = number(enemy->at("Record").at("Kills"));
            const int kills = record ? number(at(at(*record, "Record"), "Kills")) : 0;
            const QString status = !record ? u"unseen"_s : kills >= needed ? u"complete"_s : u"incomplete"_s;
            ++total;
            complete += status == u"complete"_s;
            if (!matches(m_journalFilter, {title, name, str(at(*enemy, "Location"))}) || (m_journalStatus != u"all"_s && m_journalStatus != status)) {
                continue;
            }
            QString image = u":/images/"_s + QString(title).replace(u' ', u'_');
            image += QFile::exists(image + u".png"_s) ? u".png"_s : u"_(Silksong).png"_s;
            const QString group = str(enemy->at("Group"));
            rows.append({{u"id"_s, name},
                         {u"title"_s, title},
                         {u"position"_s, number(enemy->at("Position"))},
                         {u"location"_s, str(at(*enemy, "Location"))},
                         {u"needed"_s, needed},
                         {u"kills"_s, kills},
                         {u"status"_s, status},
                         {u"respawns"_s, enemy->at("Respawning").get<bool>()},
                         {u"origin"_s,
                          group == u"steelsoul"_s         ? i18n("Steel Soul only")
                              : group == u"seaofsorrow"_s ? i18n("Sea of Sorrow")
                                                          : QString()},
                         {u"image"_s, QFile::exists(image) ? u"qrc"_s + image : QString()}});
        }
    }
    m_journalSummary = {{u"complete"_s, complete}, {u"total"_s, total}};
    m_journal.setRows(rows);
}

void Editor::setKills(const QString &enemy, const QString &title, int kills)
{
    edit(i18n("Change Kills of %1", title), [&](Json &save) {
        Engine::setKills(save, enemy.toStdString(), kills);
        return QString();
    });
}

void Editor::completeJournal(bool addUnseen, bool includeFixed)
{
    edit(i18n("Complete Journal"), [&](Json &save) {
        Engine::updateJournal(save, addUnseen, includeFixed);
        return QString();
    });
}

// --- Raw data --------------------------------------------------------------------------------------------------------

void Editor::updateRaw()
{
    QList<QVariantMap> rows;
    if (loaded()) {
        if (!m_rawFilter.isEmpty()) {
            search(m_save, {}, {}, m_rawFilter, rows);
        } else {
            // An edit can remove the part that is being shown. Go up to the nearest one that is left.
            while (!m_rawPath.isEmpty() && !resolve(m_save, m_rawPath)) {
                m_rawPath.truncate(m_rawPath.lastIndexOf(u'/'));
                Q_EMIT filterChanged();
            }
            forChildren(m_rawPath.isEmpty() ? m_save : *resolve(m_save, m_rawPath), m_rawPath, [&](const QString &pointer, const QString &label, const Json &value) {
                rows.append(rawRow(pointer, label, value));
            });
        }
    }
    m_raw.setRows(rows);
}

QVariantList Editor::rawBreadcrumbs() const
{
    QVariantList crumbs{QVariantMap{{u"label"_s, i18n("Save")}, {u"path"_s, QString()}}};
    const QStringList keys = m_rawPath.split(u'/', Qt::SkipEmptyParts);
    QString path;
    for (QString key : keys) {
        path += u'/' + key;
        const Json *value = resolve(m_save, path);
        const QString name = value ? entryName(*value) : QString();
        key.replace(u"~1"_s, u"/"_s).replace(u"~0"_s, u"~"_s);
        crumbs.append(QVariantMap{{u"label"_s, name.isEmpty() ? key : name}, {u"path"_s, path}});
    }
    return crumbs;
}

QString Editor::rawText(const QString &pointer) const
{
    const Json *value = resolve(m_save, pointer);
    if (!value) {
        return {};
    }
    return value->is_string() ? str(*value) : str(value->dump(2));
}

QString Editor::setRawText(const QString &pointer, const QString &text)
{
    const Json *old = resolve(m_save, pointer);
    if (!old) {
        return i18n("This value is no longer in the save.");
    }
    Json value;
    if (old->is_string()) {
        value = text.toStdString();
    } else {
        try {
            value = Json::parse(text.toStdString());
        } catch (const Json::exception &) {
            return old->is_number() ? i18n("Enter a number.") : i18n("The text is not valid JSON.");
        }
        // The game expects each value to keep its type
        if (!old->is_null() && typeName(value) != typeName(*old)) {
            return old->is_number() ? i18n("Enter a number.") : i18n("The value has to stay the same type.");
        }
        if (old->is_number_integer() && !value.is_number_integer()) {
            return i18n("Enter a whole number.");
        }
        if (old->is_number_float()) {
            value = value.get<double>();
        }
    }
    const QString key = pointer.sliced(pointer.lastIndexOf(u'/') + 1);
    edit(i18n("Change %1", key), [&](Json &save) {
        save.at(Json::json_pointer(pointer.toStdString())) = value;
        return QString();
    });
    return {};
}

void Editor::updateChanges()
{
    QList<QVariantMap> rows;
    if (loaded() && m_savedText.empty()) {
        rows.append({{u"id"_s, i18n("Whole save")}, {u"before"_s, i18n("damaged")}, {u"after"_s, i18n("restored from a backup")}});
    } else if (loaded() && modified()) {
        diff(Json::parse(m_savedText), m_save, {}, rows);
    }
    m_changes.setRows(rows);
}

// --- Backups ---------------------------------------------------------------------------------------------------------

void Editor::refreshBackups()
{
    QList<QVariantMap> rows;
    if (m_slot > 0) {
        for (const SaveFile::Backup &backup : SaveFile::backups(m_slot)) {
            rows.append({{u"id"_s, backup.path},
                         {u"title"_s, backup.named ? backup.name : i18n("Backup %1", backup.name)},
                         {u"named"_s, backup.named},
                         {u"date"_s, QLocale().toString(backup.date, QLocale::ShortFormat)}});
        }
    }
    m_backups.setRows(rows);
}

bool Editor::createBackup(const QString &name)
{
    try {
        SaveFile::backup(m_slot, name);
    } catch (const std::exception &error) {
        Q_EMIT failed(QString::fromUtf8(error.what()));
        return false;
    }
    refreshBackups();
    return true;
}

void Editor::restoreBackup(const QString &path, const QString &title)
{
    if (!loaded()) {
        // The save is damaged, so there is nothing to undo to. The backup becomes the open save, not yet written.
        try {
            m_save = SaveFile::parse(SaveFile::unpack(SaveFile::read(path)));
        } catch (const std::exception &error) {
            Q_EMIT failed(QString::fromUtf8(error.what()));
            return;
        }
        m_text = m_save.dump();
        m_loadError.clear();
        Q_EMIT slotChanged();
        saveChanged();
        return;
    }
    edit(i18n("Restore %1", title), [&](Json &save) {
        save = SaveFile::parse(SaveFile::unpack(SaveFile::read(path)));
        return QString();
    });
}

// --- Filters ---------------------------------------------------------------------------------------------------------

void Editor::setCheatFilter(const QString &filter)
{
    m_cheatFilter = filter;
    updateCheats();
    Q_EMIT filterChanged();
}

void Editor::setZoneFilter(const QString &filter)
{
    m_zoneFilter = filter;
    updateZones();
    Q_EMIT filterChanged();
}

void Editor::setJournalFilter(const QString &filter)
{
    m_journalFilter = filter;
    updateJournal();
    Q_EMIT filterChanged();
}

void Editor::setJournalStatus(const QString &status)
{
    m_journalStatus = status;
    updateJournal();
    Q_EMIT filterChanged();
}

void Editor::setRawFilter(const QString &filter)
{
    m_rawFilter = filter;
    updateRaw();
    Q_EMIT filterChanged();
}

void Editor::setRawPath(const QString &path)
{
    m_rawPath = path;
    m_rawFilter.clear();
    updateRaw();
    Q_EMIT filterChanged();
}
