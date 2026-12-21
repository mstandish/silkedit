#include "engine.h"

#include <algorithm>
#include <functional>
#include <map>

namespace Engine
{
namespace
{
GameData s_data;

using Keys = std::vector<std::string>;

bool isTrue(const Json &value)
{
    return value.is_boolean() && value.get<bool>();
}

// Ruby truthiness: everything but nil and false
bool truthy(const Json &value)
{
    return !value.is_null() && !(value.is_boolean() && !value.get<bool>());
}

long long integer(const Json &value)
{
    return value.is_number() ? value.get<long long>() : 0;
}

std::string text(const Json &value)
{
    return value.is_string() ? value.get<std::string>() : std::string();
}

// The keys that identify an entry in a list of objects. Entries are matched on SceneName plus ID when either list
// has both, and on Name otherwise.
Keys primaryKeys(const Json &data, const Json &changes)
{
    const Json &a = data.empty() ? at(data, "") : data.front();
    const Json &b = changes.front();
    Keys keys;
    for (const Keys &candidate : {Keys{"Name"}, Keys{"SceneName", "ID"}}) {
        if (std::ranges::all_of(candidate, [&](const std::string &k) {
                return a.contains(k) || b.contains(k);
            })) {
            keys = candidate;
        }
    }
    return keys;
}

template<typename List, typename Entry>
auto findEntry(List &list, const Entry &wanted, const Keys &keys)
{
    return std::find_if(list.begin(), list.end(), [&](const Json &entry) {
        return entry.is_object() && std::ranges::all_of(keys, [&](const std::string &k) {
                   return entry.contains(k) && equal(entry.at(k), at(wanted, k));
               });
    });
}

bool contains(const Json &list, const Json &value)
{
    return std::ranges::any_of(list, [&](const Json &entry) {
        return equal(entry, value);
    });
}

// Gets playerData.<key>.<list>, creating what is missing
Json &savedList(Json &parent, const char *key, const char *list = "savedData")
{
    Json &holder = parent[key];
    if (holder.is_null()) {
        holder = Json::object();
    }
    Json &entries = holder[list];
    if (entries.is_null()) {
        entries = Json::array();
    }
    return entries;
}

const Json &reference(const char *name)
{
    return at(at(s_data.cheats, "reference"), name);
}

bool hasSlots(const Json *crest)
{
    if (!crest) {
        return false;
    }
    const Json &slots = at(at(*crest, "Data"), "Slots");
    return slots.is_array() && !slots.empty();
}

bool isUnlocked(const Json &entry)
{
    return truthy(at(at(entry, "Data"), "IsUnlocked"));
}

// The empty slot layout of a crest, or null for a crest the reference data does not have
Json crestSlotLayout(const std::string &name)
{
    for (const Json &crest : reference("full_crests")["playerData"]["ToolEquips"]["savedData"]) {
        if (crest["Name"] == name) {
            return at(at(crest, "Data"), "Slots");
        }
    }
    return nullptr;
}

const Json &cloaklessCrest()
{
    return reference("cloakless")["playerData"]["ToolEquips"]["savedData"].front();
}

// Gives the named crests to a save, and moves an equipped crest up to its final version among them. A crest the save
// already has, unlocked and with slots, is left as it is. An upgraded crest that is missing takes its slots and tools
// from the version before it, as the game does.
void grantCrests(Json &pd, const Keys &names)
{
    static const std::map<std::string, Keys> upgradeSources{
        {"Hunter_v2", {"Hunter"}},
        {"Hunter_v3", {"Hunter_v2", "Hunter"}},
        {"Seafarer_v2", {"Seafarer"}},
    };
    static const std::map<std::string, std::string> finalVersions{
        {"Hunter", "Hunter_v3"},
        {"Hunter_v2", "Hunter_v3"},
        {"Seafarer", "Seafarer_v2"},
    };

    Json &saved = savedList(pd, "ToolEquips");
    for (const std::string &name : names) {
        if (!findByName(saved, name)) {
            saved.push_back({{"Name", name}});
        }
        Json &crest = *findByName(saved, name);
        if (hasSlots(&crest) && isUnlocked(crest)) {
            continue;
        }
        Json data = crest.contains("Data") && crest["Data"].is_object() ? crest["Data"] : Json::object();
        if (!hasSlots(&crest)) {
            Json slots;
            bool found = false;
            if (const auto sources = upgradeSources.find(name); sources != upgradeSources.end()) {
                for (const std::string &source : sources->second) {
                    const Json *from = findByName(saved, source);
                    if (hasSlots(from) && isUnlocked(*from)) {
                        slots = from->at("Data").at("Slots");
                        found = true;
                        break;
                    }
                }
            }
            if (!found) {
                slots = crestSlotLayout(name);
            }
            data["Slots"] = slots.is_null() ? Json::array() : slots;
        }
        data["IsUnlocked"] = true;
        data["DisplayNewIndicator"] = false;
        crest["Data"] = data;
    }

    // Only the equipped crest moves up. The game leaves the previous crest as it was.
    const auto final = finalVersions.find(text(at(pd, "CurrentCrestID")));
    if (final != finalVersions.end() && std::ranges::find(names, final->second) != names.end()) {
        pd["CurrentCrestID"] = final->second;
    }
}

Status mergeEntry(Json &save, const Json &entry, bool enforceAct, SoftReqs softReqs)
{
    if (enforceAct && entry.contains("min_act") && gameAct(save) < integer(entry["min_act"])) {
        return Status::FailedActCheck;
    }
    const Json &hard = at(entry, "hard_reqs");
    if (hard.is_object() && !hard.empty() && !verifyHash(save, hard)) {
        return Status::FailedHardReqs;
    }
    const Json &soft = at(entry, "soft_reqs");
    if (softReqs != SoftReqs::Ignore && soft.is_object() && !soft.empty() && !verifyHash(save, soft)) {
        if (softReqs == SoftReqs::Check) {
            return Status::FailedSoftReqs;
        }
        mergeHash(save, soft);
    }
    mergeHash(save, entry.at("data"));
    return Status::Success;
}

// --- Cheats that need code -------------------------------------------------------------------------------------------

Status unkill(Json &save)
{
    Json &pd = save["playerData"];
    if (integer(at(pd, "permadeathMode")) == 2) {
        pd["permadeathMode"] = 1;
    }
    pd["geo"] = integer(at(pd, "geo")) + integer(at(pd, "HeroCorpseMoneyPool"));
    pd["HeroDeathScenePos"] = {{"x", 0.0}, {"y", 0.0}};
    pd["HeroDeathSceneSize"] = {{"x", 0.0}, {"y", 0.0}};
    pd["HeroCorpseType"] = 0;
    pd["HeroCorpseMoneyPool"] = 0;
    pd["IsSilkSpoolBroken"] = false;
    pd.erase("HeroCorpseMarkerGuid");
    pd.erase("HeroCorpseScene");
    return Status::Success;
}

void addCloaklessCrest(Json &pd)
{
    Json &crests = savedList(pd, "ToolEquips");
    if (!findByName(crests, "Cloakless")) {
        crests.push_back(cloaklessCrest());
    }
}

// Puts the player in the cell in The Slab as the game does on capture: cloakless, with rosaries and shards held in the
// temporary stores until the cloak is won back. Refused on a save that has already been to The Slab or met the cloak
// battle, and on one that is already cloakless, whose stores would be overwritten.
Status capture(Json &save)
{
    Json &pd = save["playerData"];
    if (truthy(at(pd, "visitedSlab")) || truthy(at(pd, "slab_cloak_battle_encountered")) || truthy(at(pd, "slab_cloak_battle_completed"))
        || text(at(pd, "CurrentCrestID")) == "Cloakless") {
        return Status::FailedHardReqs;
    }
    pd["TempGeoStore"] = integer(at(pd, "TempGeoStore")) + integer(at(pd, "geo"));
    pd["geo"] = 0;
    pd["TempShellShardStore"] = integer(at(pd, "TempShellShardStore")) + integer(at(pd, "ShellShards"));
    pd["ShellShards"] = 0;
    pd["silk"] = 0;
    pd["PreviousCrestID"] = Json(at(pd, "CurrentCrestID"));
    pd["CurrentCrestID"] = "Cloakless";
    addCloaklessCrest(pd);
    pd["atBench"] = false;
    pd["respawnScene"] = "Slab_03";
    pd["mapZone"] = 7;
    pd["extraRestZone"] = 0;
    pd["respawnMarkerName"] = "Caged Respawn Marker";
    pd["respawnType"] = 0;
    return Status::Success;
}

Status maxShards(Json &save)
{
    Json &pd = save["playerData"];
    pd["ShellShards"] = 400 + integer(at(pd, "ToolPouchUpgrades")) * 100;
    return Status::Success;
}

// Only refills liquids whose tool has been obtained, so the cheat never grants new ones
Status maxLiquids(Json &save)
{
    Json liquids = Json::array();
    for (const Json &liquid : reference("max_liquids")["data"]["playerData"]["ToolLiquids"]["savedData"]) {
        if (toolOwned(save, liquid["Name"])) {
            liquids.push_back(liquid);
        }
    }
    if (!liquids.empty()) {
        Json changes;
        changes["playerData"]["ToolLiquids"]["savedData"] = liquids;
        mergeHash(save, changes);
    }
    return Status::Success;
}

Status refresh(Json &save)
{
    maxShards(save);
    return maxLiquids(save);
}

Status maxEverything(Json &save)
{
    for (const char *name : {"all_health_masks",
                             "all_silk_spools",
                             "all_weapon_upgrades",
                             "all_toolkits_and_pouches",
                             "all_abilities",
                             "all_crests",
                             "all_crest_unlocks",
                             "all_eva_upgrades",
                             "all_spells",
                             "all_tools",
                             "max_liquids",
                             "give_consumables",
                             "max_rosaries",
                             "max_shards"}) {
        if (const Status status = applyCheat(save, name); status != Status::Success) {
            return status;
        }
    }
    return Status::Success;
}

Status allCrests(Json &save)
{
    Keys names;
    for (const Json &crest : reference("all_crests")["data"]["playerData"]["ToolEquips"]["savedData"]) {
        names.push_back(crest["Name"]);
    }
    grantCrests(save["playerData"], names);
    return Status::Success;
}

// Everything Eva gives: the two extra tool slots and both upgrades of the Hunter crest. Tools already in the extra
// slots and crests already in the save are kept.
Status allEvaUpgrades(Json &save)
{
    Json changes = s_data.cheats["cheats"]["all_eva_upgrades"]["data"];
    const Json extras = changes["playerData"]["ExtraToolEquips"]["savedData"];
    changes["playerData"].erase("ExtraToolEquips");
    mergeHash(save, changes);
    Json &pd = save["playerData"];
    Json &saved = savedList(pd, "ExtraToolEquips");
    for (const Json &extra : extras) {
        if (!findByName(saved, text(extra["Name"]))) {
            saved.push_back(extra);
        }
    }
    grantCrests(pd, {"Hunter", "Hunter_v2", "Hunter_v3"});
    return Status::Success;
}

Status allCrestUnlocks(Json &save)
{
    for (Json &crest : savedList(save["playerData"], "ToolEquips")) {
        if (at(crest, "Data").is_null()) {
            crest["Data"] = Json::object();
        }
        if (!hasSlots(&crest)) {
            const Json slots = crestSlotLayout(text(crest["Name"]));
            if (slots.is_null()) {
                continue;
            }
            crest["Data"]["Slots"] = slots;
        }
        for (Json &slot : crest["Data"]["Slots"]) {
            slot["IsUnlocked"] = true;
        }
    }
    return Status::Success;
}

// Only tools already obtained are refilled, so the cheat never grants new ones
Status maxToolUses(Json &save)
{
    const Json &ref = reference("max_tool_uses");
    for (Json &tool : savedList(save["playerData"], "Tools")) {
        if (!isUnlocked(tool)) {
            continue;
        }
        if (contains(ref["tools"], tool["Name"])) {
            tool["Data"]["AmountLeft"] = ref["amount"];
        } else if (contains(ref["single_charge_tools"], tool["Name"])) {
            tool["Data"]["AmountLeft"] = ref["single_charge_amount"];
        }
    }
    return Status::Success;
}

Status overchargeTools(Json &save)
{
    for (Json &tool : savedList(save["playerData"], "Tools")) {
        tool["Data"]["AmountLeft"] = 1000;
    }
    return Status::Success;
}

Status toggleMapReveal(Json &save)
{
    Json &pd = save["playerData"];
    pd["mapAllRooms"] = !truthy(at(pd, "mapAllRooms"));
    return Status::Success;
}

bool fleasRevealed(const Json &pd)
{
    for (const auto &[key, value] : pd.items()) {
        if (key.starts_with("hasPinFlea") && !truthy(value)) {
            return false;
        }
    }
    return true;
}

Status toggleFleaReveal(Json &save)
{
    Json &pd = save["playerData"];
    const bool reveal = !fleasRevealed(pd);
    for (auto it = pd.begin(); it != pd.end(); ++it) {
        if (it.key().starts_with("hasPinFlea")) {
            it.value() = reveal;
        }
    }
    return Status::Success;
}

Status toggleCloakless(Json &save)
{
    Json &pd = save["playerData"];
    const Json crest = at(pd, "CurrentCrestID");
    if (text(crest) != "Cloakless") {
        pd["TempGeoStore"] = integer(at(pd, "geo"));
        pd["geo"] = 0;
        pd["TempShellShardStore"] = integer(at(pd, "ShellShards"));
        pd["ShellShards"] = 0;
        pd["PreviousCrestID"] = crest;
        pd["CurrentCrestID"] = "Cloakless";
        pd["slab_cloak_battle_encountered"] = false;
        pd["slab_cloak_battle_completed"] = false;
        addCloaklessCrest(pd);
    } else {
        pd["geo"] = integer(at(pd, "TempGeoStore"));
        pd["TempGeoStore"] = 0;
        pd["ShellShards"] = integer(at(pd, "TempShellShardStore"));
        pd["TempShellShardStore"] = 0;
        pd["CurrentCrestID"] = Json(at(pd, "PreviousCrestID"));
        pd["PreviousCrestID"] = "Cloakless";
    }
    return Status::Success;
}

// Puts the Witch's curse on, or takes the Cursed crest off again. Turning it off only changes the equipped crest back:
// the curse, its memory and its quest stay completed. Refused while cloakless, since both use the equipped crest.
Status toggleCurse(Json &save)
{
    const std::string crest = text(at(save["playerData"], "CurrentCrestID"));
    if (crest == "Cloakless") {
        return Status::FailedHardReqs;
    }
    static const char *questName = "Wood Witch Curse";
    if (crest != "Cursed") {
        Json seen;
        if (const Json *quest = findByName(savedList(save["playerData"], "QuestCompletionData"), questName)) {
            seen = at(at(*quest, "Data"), "HasBeenSeen");
        }
        mergeHash(save, reference("curse"));
        Json &pd = save["playerData"];
        if (!seen.is_null()) {
            // A quest entry already in the save keeps its seen state
            (*findByName(savedList(pd, "QuestCompletionData"), questName))["Data"]["HasBeenSeen"] = seen;
        }
        pd["PreviousCrestID"] = crest;
        return Status::Success;
    }

    Json &pd = save["playerData"];
    Json &crests = savedList(pd, "ToolEquips");
    for (const std::string &candidate : {text(at(pd, "PreviousCrestID")), std::string("Hunter_v3"), std::string("Hunter_v2"), std::string("Hunter")}) {
        const Json *entry = findByName(crests, candidate);
        if (entry && isUnlocked(*entry)) {
            pd["CurrentCrestID"] = candidate;
            pd["PreviousCrestID"] = "Cursed";
            return Status::Success;
        }
    }
    return Status::FailedHardReqs;
}

Status togglePermadeathMode(Json &save)
{
    Json &pd = save["playerData"];
    pd["permadeathMode"] = integer(at(pd, "permadeathMode")) == 0 ? 1 : 0;
    return Status::Success;
}

Status toggleFlyMode(Json &save)
{
    Json &pd = save["playerData"];
    pd["infiniteAirJump"] = !truthy(at(pd, "infiniteAirJump"));
    return Status::Success;
}

// Makes one Old Heart the memento placed in the Bellhome, in place of any other heart there. The game only ever keeps
// one of the four. Other mementos are left alone.
Status mementoHeart(Json &save, const std::string &heart)
{
    static const Keys hearts{"Flower Heart", "Coral Heart", "Hunter Heart", "Clover Heart"};
    Json &saved = savedList(save["playerData"], "MementosDeposited");
    Json kept = Json::array();
    for (const Json &memento : saved) {
        const std::string name = text(at(memento, "Name"));
        if (name == heart || std::ranges::find(hearts, name) == hearts.end()) {
            kept.push_back(memento);
        }
    }
    saved = kept;
    if (!findByName(saved, heart)) {
        saved.push_back({{"Name", heart}});
    }
    (*findByName(saved, heart))["Data"] = {{"IsDeposited", true}, {"HasSeenInRelicBoard", true}};
    return Status::Success;
}

// Destroys every Void Mass, as listed in voidmasses.json, which also says how the save records them. The two on the
// Styx nest are recorded by one flag, and do not exist in Steel Soul mode. The journal gains one kill for each mass
// destroyed here, and the Dark Hearts wish is started unless it was already started or completed.
Status destroyVoidMasses(Json &save)
{
    if (gameAct(save) != 3) {
        return Status::FailedHardReqs;
    }
    const Json &ref = s_data.voidMasses["save_data"];
    const Json &perMass = ref["per_mass"];
    const Json &journal = ref["journal"];
    const Json &quest = ref["quest"];
    const Json &nest = ref["styx_nest"];
    const Keys matchOn = perMass["match_on"].get<Keys>();
    long long destroyed = 0;

    if (at(save, "sceneData").is_null()) {
        save["sceneData"] = Json::object();
    }
    Json &bools = savedList(save["sceneData"], "persistentBools", "serializedList");
    for (const Json &group : s_data.voidMasses["masses"]) {
        for (const Json &mass : group["save_entries"]) {
            if (mass["SceneName"] == nest["scene"]) {
                continue;
            }
            auto entry = findEntry(bools, mass, matchOn);
            if (entry != bools.end() && isTrue(at(*entry, "Value"))) {
                continue;
            }
            if (entry == bools.end()) {
                bools.push_back(mass);
                entry = std::prev(bools.end());
            }
            for (const auto &[key, value] : perMass["destroyed_entry"].items()) {
                (*entry)[key] = value;
            }
            ++destroyed;
        }
    }

    Json &pd = save["playerData"];
    const std::string flag = nest["flag"];
    if (integer(at(pd, "permadeathMode")) == 0 && !isTrue(at(pd, flag))) {
        pd[flag] = true;
        destroyed += integer(nest["masses"]);
    }

    // The kill count is worked out first and written last, since adding keys to playerData moves its values
    const std::string enemy = journal["Name"];
    {
        Json &kills = savedList(pd, "EnemyJournalKillData", "list");
        if (!findByName(kills, enemy)) {
            kills.push_back({{"Name", enemy}, {"Record", journal["new_record"]}});
        }
    }
    long long kills = integer(at(at(*findByName(savedList(pd, "EnemyJournalKillData", "list"), enemy), "Record"), "Kills"))
        + destroyed * integer(journal["kills_per_mass"]);

    const std::string wishName = quest["Name"];
    Json &quests = savedList(pd, "QuestCompletionData");
    if (!findByName(quests, wishName)) {
        quests.push_back({{"Name", wishName}, {"Data", Json::object()}});
    }
    Json &wish = (*findByName(quests, wishName))["Data"];
    const bool completed = std::ranges::any_of(quest["completed_when"], [&](const Json &key) {
        return isTrue(at(wish, key.get<std::string>()));
    });
    if (!completed) {
        if (!isTrue(at(wish, "IsAccepted"))) {
            wish = quest["started_data"];
        }
        kills = std::max(kills, integer(quest["kills_required"]));
    }

    Json &record = (*findByName(savedList(pd, "EnemyJournalKillData", "list"), enemy))["Record"];
    record["Kills"] = kills;
    record["HasBeenSeen"] = true;
    return Status::Success;
}

const std::map<std::string, std::function<Status(Json &)>> &codedCheats()
{
    static const std::map<std::string, std::function<Status(Json &)>> cheats{
        {"unkill", unkill},
        {"capture", capture},
        {"refresh", refresh},
        {"max_everything", maxEverything},
        {"max_shards", maxShards},
        {"max_liquids", maxLiquids},
        {"all_crests", allCrests},
        {"all_eva_upgrades", allEvaUpgrades},
        {"all_crest_unlocks", allCrestUnlocks},
        {"max_tool_uses", maxToolUses},
        {"overcharge_tools", overchargeTools},
        {"toggle_map_reveal", toggleMapReveal},
        {"toggle_flea_reveal", toggleFleaReveal},
        {"toggle_cloakless", toggleCloakless},
        {"toggle_curse", toggleCurse},
        {"toggle_permadeath_mode", togglePermadeathMode},
        {"toggle_fly_mode", toggleFlyMode},
        {"memento_heart_flower", [](Json &s) { return mementoHeart(s, "Flower Heart"); }},
        {"memento_heart_coral", [](Json &s) { return mementoHeart(s, "Coral Heart"); }},
        {"memento_heart_hunter", [](Json &s) { return mementoHeart(s, "Hunter Heart"); }},
        {"memento_heart_clover", [](Json &s) { return mementoHeart(s, "Clover Heart"); }},
        {"destroy_voidmasses", destroyVoidMasses},
    };
    return cheats;
}
}

const char *statusName(Status status)
{
    switch (status) {
    case Status::Success:
        return "success";
    case Status::NotFound:
        return "not_found";
    case Status::FailedActCheck:
        return "failed_act_check";
    case Status::FailedHardReqs:
        return "failed_hard_reqs";
    case Status::FailedSoftReqs:
        return "failed_soft_reqs";
    case Status::AlreadyActive:
        return "already_active";
    case Status::NotActive:
        return "not_active";
    case Status::NotSupported:
        return "not_supported";
    case Status::NotOwned:
        return "not_owned";
    case Status::NoFreeSlot:
        return "no_free_slot";
    }
    return "";
}

void setGameData(GameData data)
{
    s_data = std::move(data);
}

const GameData &gameData()
{
    return s_data;
}

const Json &at(const Json &object, std::string_view key)
{
    static const Json null;
    if (!object.is_object()) {
        return null;
    }
    const auto it = object.find(std::string(key));
    return it == object.end() ? null : *it;
}

Json *findByName(Json &list, std::string_view name)
{
    for (Json &entry : list) {
        const Json &entryName = at(entry, "Name");
        if (entryName.is_string() && entryName.get_ref<const std::string &>() == name) {
            return &entry;
        }
    }
    return nullptr;
}

bool equal(const Json &a, const Json &b)
{
    if (a.is_object() && b.is_object()) {
        return a.size() == b.size() && std::ranges::all_of(a.items(), [&](const auto &item) {
                   return b.contains(item.key()) && equal(item.value(), b.at(item.key()));
               });
    }
    if (a.is_array() && b.is_array()) {
        return std::equal(a.begin(), a.end(), b.begin(), b.end(), equal);
    }
    return a == b;
}

int gameAct(const Json &save)
{
    const Json &pd = at(save, "playerData");
    const auto any = [&](std::initializer_list<const char *> keys) {
        return std::ranges::any_of(keys, [&](const char *key) {
            return truthy(at(pd, key));
        });
    };
    if (any({"act3MapUpdated", "act3_wokeUp"})) {
        return 3;
    }
    return any({"act2Started", "visitedCitadel", "defeatedLastJudge"}) ? 2 : 1;
}

void mergeHash(Json &data, const Json &changes)
{
    for (const auto &[key, change] : changes.items()) {
        Json &value = data[key];
        if (change.is_object() && value.is_object()) {
            mergeHash(value, change);
        } else if (change.is_array() && value.is_array()) {
            if (!change.empty() && change.front().is_object()) {
                if (value.empty()) {
                    value = change;
                    continue;
                }
                const Keys keys = primaryKeys(value, change);
                for (const Json &entry : change) {
                    if (const auto it = findEntry(value, entry, keys); it != value.end()) {
                        mergeHash(*it, entry);
                    } else {
                        value.push_back(entry);
                    }
                }
            } else {
                Json merged = Json::array();
                for (const Json *list : {static_cast<const Json *>(&value), &change}) {
                    for (const Json &entry : *list) {
                        if (!contains(merged, entry)) {
                            merged.push_back(entry);
                        }
                    }
                }
                value = merged;
            }
        } else {
            value = change;
        }
    }
}

bool verifyHash(const Json &data, const Json &reqs)
{
    return unmetReqs(data, reqs).empty();
}

std::vector<UnmetReq> unmetReqs(const Json &data, const Json &reqs, const std::string &path)
{
    std::vector<UnmetReq> unmet;
    if (!reqs.is_object()) {
        return unmet;
    }
    const auto append = [&](std::vector<UnmetReq> more) {
        unmet.insert(unmet.end(), more.begin(), more.end());
    };
    for (const auto &[key, req] : reqs.items()) {
        const std::string here = path.empty() ? key : path + "." + key;
        const Json &value = at(data, key);
        if (req.is_object() && value.is_object()) {
            append(unmetReqs(value, req, here));
        } else if (req.is_array() && value.is_array()) {
            if (!req.empty() && req.front().is_object()) {
                const Keys keys = primaryKeys(value, req);
                for (const Json &entry : req) {
                    std::string label;
                    for (const std::string &k : keys) {
                        label += (label.empty() ? "" : " / ") + text(at(entry, k));
                    }
                    const std::string entryPath = here + ".[" + label + "]";
                    if (const auto it = findEntry(value, entry, keys); it != value.end()) {
                        append(unmetReqs(*it, entry, entryPath));
                    } else {
                        unmet.push_back({entryPath, "present", ""});
                    }
                }
            } else {
                for (const Json &entry : req) {
                    if (!contains(value, entry)) {
                        unmet.push_back({here, entry.dump(), ""});
                    }
                }
            }
        } else if (!equal(value, req)) {
            unmet.push_back({here, req.dump(), data.contains(key) ? value.dump() : ""});
        }
    }
    return unmet;
}

std::vector<std::string> cheatNames()
{
    std::vector<std::string> names;
    for (const auto &[name, cheat] : codedCheats()) {
        names.push_back(name);
    }
    for (const auto &item : s_data.cheats["cheats"].items()) {
        if (!codedCheats().contains(item.key())) {
            names.push_back(item.key());
        }
    }
    std::ranges::sort(names);
    return names;
}

Status applyCheat(Json &save, const std::string &name)
{
    if (const auto coded = codedCheats().find(name); coded != codedCheats().end()) {
        return coded->second(save);
    }
    const Json &cheat = at(s_data.cheats["cheats"], name);
    return cheat.is_null() ? Status::NotFound : mergeEntry(save, cheat, false, SoftReqs::Check);
}

std::string cheatState(const Json &save, const std::string &name)
{
    const Json &pd = at(save, "playerData");
    const auto onOff = [](bool on) {
        return on ? "on" : "off";
    };
    if (name == "toggle_map_reveal") {
        return onOff(truthy(at(pd, "mapAllRooms")));
    }
    if (name == "toggle_flea_reveal") {
        return onOff(fleasRevealed(pd));
    }
    if (name == "toggle_cloakless") {
        return onOff(text(at(pd, "CurrentCrestID")) == "Cloakless");
    }
    if (name == "toggle_curse") {
        return onOff(text(at(pd, "CurrentCrestID")) == "Cursed");
    }
    if (name == "toggle_permadeath_mode") {
        return onOff(integer(at(pd, "permadeathMode")) != 0);
    }
    if (name == "toggle_fly_mode") {
        return onOff(truthy(at(pd, "infiniteAirJump")));
    }
    if (!codedCheats().contains(name)) {
        const Json &cheat = at(s_data.cheats["cheats"], name);
        if (!cheat.is_null() && verifyHash(save, cheat.at("data"))) {
            return "applied";
        }
    }
    return {};
}

const Json *findZone(const std::string &slug)
{
    const auto dot = slug.find('.');
    if (dot == std::string::npos || slug.starts_with('_')) {
        return nullptr;
    }
    const Json &zone = at(at(s_data.zones, slug.substr(0, dot)), slug.substr(dot + 1));
    return zone.is_null() ? nullptr : &zone;
}

Status zoneTo(Json &save, const std::string &slug, bool enforceAct, SoftReqs softReqs)
{
    const Json *zone = findZone(slug);
    return zone ? mergeEntry(save, *zone, enforceAct, softReqs) : Status::NotFound;
}

std::string zoneDescription(const Json &zone)
{
    const Json &wanted = at(at(zone, "data"), "playerData");
    for (const Json &region : at(s_data.newZones, "zonedata")) {
        for (const Json &type : region) {
            for (const Json &location : type) {
                const Json &pd = at(at(location, "data"), "playerData");
                if (!pd.is_null() && at(pd, "respawnScene") == at(wanted, "respawnScene")
                    && at(pd, "respawnMarkerName") == at(wanted, "respawnMarkerName")) {
                    return text(at(location, "description"));
                }
            }
        }
    }
    return {};
}

namespace
{
std::string slotPrefix()
{
    return s_data.alwaysActive["slot_prefix"];
}

// The always-active slots in the save, ordered by number. The list also holds the game's own slots, which are never
// returned.
std::vector<Json *> toolSlots(Json &save)
{
    std::vector<Json *> slots;
    const std::string prefix = slotPrefix();
    const Json &pd = at(save, "playerData");
    if (!at(at(pd, "ExtraToolEquips"), "savedData").is_array()) {
        return slots;
    }
    for (Json &entry : save["playerData"]["ExtraToolEquips"]["savedData"]) {
        if (text(at(entry, "Name")).starts_with(prefix)) {
            slots.push_back(&entry);
        }
    }
    std::ranges::stable_sort(slots, {}, [&](const Json *entry) {
        return std::atoi(text(at(*entry, "Name")).c_str() + prefix.size());
    });
    return slots;
}

std::string equippedTool(const Json &slot)
{
    return text(at(at(slot, "Data"), "EquippedTool"));
}
}

std::vector<std::string> activeTools(const Json &save)
{
    std::vector<std::string> tools;
    for (const Json *slot : toolSlots(const_cast<Json &>(save))) {
        if (const std::string tool = equippedTool(*slot); !tool.empty()) {
            tools.push_back(tool);
        }
    }
    return tools;
}

bool toolOwned(const Json &save, const std::string &tool)
{
    const Json &tools = at(at(at(save, "playerData"), "Tools"), "savedData");
    return tools.is_array() && std::ranges::any_of(tools, [&](const Json &entry) {
        return text(at(entry, "Name")) == tool && isUnlocked(entry);
    });
}

Status addTool(Json &save, const std::string &tool, bool force)
{
    const std::vector<std::string> active = activeTools(save);
    if (std::ranges::find(active, tool) != active.end()) {
        return Status::AlreadyActive;
    }
    if (!force && !at(s_data.alwaysActive, "tools").contains(tool)) {
        return Status::NotSupported;
    }
    if (!force && !toolOwned(save, tool)) {
        return Status::NotOwned;
    }
    Json *slot = nullptr;
    const std::vector<Json *> slots = toolSlots(save);
    for (Json *candidate : slots) {
        if (equippedTool(*candidate).empty()) {
            slot = candidate;
            break;
        }
    }
    if (!slot) {
        std::string free;
        for (int i = 0; i < integer(s_data.alwaysActive["slots"]) && free.empty(); ++i) {
            const std::string name = slotPrefix() + std::to_string(i);
            if (std::ranges::none_of(slots, [&](const Json *entry) {
                    return text(entry->at("Name")) == name;
                })) {
                free = name;
            }
        }
        if (free.empty()) {
            return Status::NoFreeSlot;
        }
        Json &saved = savedList(save["playerData"], "ExtraToolEquips");
        saved.push_back({{"Name", free}});
        slot = &saved.back();
    }
    Json &data = (*slot)["Data"];
    data["EquippedTool"] = tool;
    if (!data.contains("IsUnlocked")) {
        data["IsUnlocked"] = false;
    }
    return Status::Success;
}

// The slot stays in the save, empty, as the Simple Cheats mod leaves it
Status removeTool(Json &save, const std::string &tool)
{
    Status status = Status::NotActive;
    for (Json *slot : toolSlots(save)) {
        if (equippedTool(*slot) == tool) {
            (*slot)["Data"]["EquippedTool"] = "";
            status = Status::Success;
        }
    }
    return status;
}

std::vector<const Json *> knownEnemies()
{
    std::vector<const Json *> enemies;
    for (const Json &enemy : s_data.enemies["playerData"]["EnemyJournalKillData"]["list"]) {
        enemies.push_back(&enemy);
    }
    std::ranges::stable_sort(enemies, {}, [](const Json *enemy) {
        return integer(enemy->at("Position"));
    });
    return enemies;
}

const Json *journalRecord(const Json &save, const std::string &name)
{
    const Json &list = at(at(at(save, "playerData"), "EnemyJournalKillData"), "list");
    return list.is_array() ? findByName(const_cast<Json &>(list), name) : nullptr;
}

int updateJournal(Json &save, bool addUnseen, bool includeFixed)
{
    int changed = 0;
    Json &list = savedList(save["playerData"], "EnemyJournalKillData", "list");
    for (const Json *enemy : knownEnemies()) {
        if (!includeFixed && !isTrue(enemy->at("Respawning"))) {
            continue;
        }
        const long long needed = integer(enemy->at("Record").at("Kills"));
        Json *entry = findByName(list, text(enemy->at("Name")));
        if (!entry) {
            if (addUnseen) {
                list.push_back({{"Name", enemy->at("Name")}, {"Record", {{"Kills", needed}, {"HasBeenSeen", false}}}});
                ++changed;
            }
        } else if (integer(at(at(*entry, "Record"), "Kills")) < needed) {
            (*entry)["Record"]["Kills"] = needed;
            (*entry)["Record"]["HasBeenSeen"] = true;
            ++changed;
        }
    }
    return changed;
}

void setKills(Json &save, const std::string &name, int kills)
{
    Json &list = savedList(save["playerData"], "EnemyJournalKillData", "list");
    if (Json *entry = findByName(list, name)) {
        (*entry)["Record"]["Kills"] = kills;
    } else {
        list.push_back({{"Name", name}, {"Record", {{"Kills", kills}, {"HasBeenSeen", false}}}});
    }
}
}
