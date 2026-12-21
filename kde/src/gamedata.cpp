#include "gamedata.h"

#include "engine.h"

#include <QFile>

using namespace Qt::StringLiterals;

static Engine::Json load(const QString &name)
{
    QFile file(u":/gamedata/"_s + name);
    if (!file.open(QIODevice::ReadOnly)) {
        qFatal("Missing resource: %s", qPrintable(name));
    }
    const QByteArray bytes = file.readAll();
    return Engine::Json::parse(bytes.begin(), bytes.end());
}

void loadGameData()
{
    Engine::setGameData({
        .cheats = load(u"cheatdata.json"_s),
        .zones = load(u"zones.json"_s),
        .newZones = load(u"zones_new.json"_s),
        .enemies = load(u"enemylist.json"_s),
        .alwaysActive = load(u"alwaysactive.json"_s),
        .voidMasses = load(u"voidmasses.json"_s),
    });
}
