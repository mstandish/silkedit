// The silkedit cheat engine, ported from lib/silkedit/cheats/*.rb. The data it works from is the same YAML the Ruby
// code reads, converted to JSON at build time. tests/parity.sh compares the two on a real save.
#pragma once

#include <nlohmann/json.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace Engine
{
// Ordered, so that a save is written back with its keys in the order the game wrote them
using Json = nlohmann::ordered_json;

enum class Status {
    Success,
    NotFound,
    FailedActCheck,
    FailedHardReqs,
    FailedSoftReqs,
    AlreadyActive,
    NotActive,
    NotSupported,
    NotOwned,
    NoFreeSlot,
};

const char *statusName(Status status);

struct UnmetReq {
    std::string path;
    std::string expected;
    std::string actual;
};

enum class SoftReqs {
    Check, // refuse when they are not met
    Apply, // write them into the save first
    Ignore, // neither check nor write them
};

// The parsed contents of lib/silkedit/config/silksong
struct GameData {
    Json cheats;
    Json zones;
    Json newZones;
    Json enemies;
    Json alwaysActive;
    Json voidMasses;
};

// Must be called once before anything else in this namespace
void setGameData(GameData data);
const GameData &gameData();

// The value under a key, or null when the key is missing or this is not an object
const Json &at(const Json &object, std::string_view key);
// The entry of a list whose Name is the given one, or nullptr
Json *findByName(Json &list, std::string_view name);
// Equality that ignores the order of object keys
bool equal(const Json &a, const Json &b);

int gameAct(const Json &save);
void mergeHash(Json &data, const Json &changes);
bool verifyHash(const Json &data, const Json &reqs);
std::vector<UnmetReq> unmetReqs(const Json &data, const Json &reqs, const std::string &path = {});

// Cheats. On any status other than Success the save may be half changed, so work on a copy.
std::vector<std::string> cheatNames();
Status applyCheat(Json &save, const std::string &name);
// "on" or "off" for a toggle, "applied" when a cheat would change nothing, otherwise empty
std::string cheatState(const Json &save, const std::string &name);

// Zones, by "region.spawnpoint"
const Json *findZone(const std::string &slug);
Status zoneTo(Json &save, const std::string &slug, bool enforceAct, SoftReqs softReqs);
// The description zones_new.yaml has for the same spawn point, or empty
std::string zoneDescription(const Json &zone);

// Always-active tools, by save name
std::vector<std::string> activeTools(const Json &save);
bool toolOwned(const Json &save, const std::string &tool);
Status addTool(Json &save, const std::string &tool, bool force);
Status removeTool(Json &save, const std::string &tool);

// Journal
std::vector<const Json *> knownEnemies();
const Json *journalRecord(const Json &save, const std::string &name);
// Raises kills to the number needed. With addUnseen, also adds entries that are not in the journal yet. Enemies that
// do not respawn are left alone unless includeFixed is set. Returns the number of entries changed.
int updateJournal(Json &save, bool addUnseen, bool includeFixed);
void setKills(Json &save, const std::string &name, int kills);
}
