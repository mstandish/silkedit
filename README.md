# Silkedit

Silkedit is a tool that allows quick and easy editing of savefiles for Hollow Knight and Silksong.

It has built-in cheats, can make tools always active without equipping them, can zone the player to nearly any bench or spawn point in the game (such as spawning where you obtain a skill), can edit the enemy journal to quickly update all required kills, and can save and restore the state of savefiles to provide you with a much larger save capacity.

What's useful to note is that the game has a few seconds in between when you exit a game and when the main menu gets loaded during which you can apply cheats to your savefile. This means that you don't have to exit out of the game to reload your cheats - just quit to the main menu and run silkedit before it loads.

Basic usage:

```bash
# Either supply the savegame number directly...
silkedit -s 1 cheat all_health_masks all_silk_spools quill_purple

# ...or keep it in an environment variable
export SILKEDIT_SAVENUM=1
silkedit cheat all_health_masks all_silk_spools quill_purple

# Un-kill your character, even in Silk Soul Mode
silkedit cheat unkill

# List all cheats and zones
silkedit cheat -l
silkedit zone -l

# Spawn at a different point when reloading the game
silkedit zone terminus

# Show a spawn point's description, spawn data and requirements
silkedit zone info terminus

# Choose which Old Heart is kept as the memento in your Bellhome
silkedit cheat memento_heart_coral

# Make tools always active, without equipping them on a crest
silkedit alwaysactive list
silkedit alwaysactive add "Magnetite Brooch" compass
silkedit alwaysactive remove compass
silkedit alwaysactive clear

# Analyze or edit your enemy kill records
# If you have a terminal emulator compatible with `imgcat` (such as iterm2),
# an image of each enemy is also shown. Add --no-images to turn that off.
silkedit journal info
silkedit journal info 116
silkedit journal info 115 116 117
silkedit journal info squirrm
silkedit journal list
silkedit journal list incomplete
silkedit journal list unseen
silkedit journal update kills
silkedit journal update complete

# Show one line per enemy, without location or image
silkedit journal list incomplete --simple

# Keep the table, without the images
silkedit journal list incomplete --no-images

# Limit any journal action to one or more groups of entries:
# base, steelsoul or seaofsorrow. Without --group, every entry is used.
silkedit journal list incomplete --group seaofsorrow
silkedit journal update complete -g base -g seaofsorrow

# Or load up a pre-defined savefile to any slot
silkedit permaload -n v1.0_silksoul_mode_act3complete
```

All available commands:
```
$ silkedit -h
  alwaysactive      Makes tools always active, without equipping them on a crest
  backup            Backs up the savefile
  restore           Restore a backup to the savefile. Providing no parameters restores the latest backup.
  cheat             Applies one or more cheats to the selected savefile
  edit              Edit the savefile directly
  diff              Diffs the current savegame against the latest backup, a specified backup, or a different save
  journal           Manages the journal of enemy kills
  permasave         Saves a local copy of a game into the config to restore later.
  permaload         Restores a permasave into the slot
  unpack            Unpacks a save file or backup to JSON/YAML for manual editing
  repack            Packs the JSON/YAML to the savefile
  zone              Zones the character to a different respawn point
  mkzone            Adds a new spawn point to the library
```

Available cheats:

```
$ silkedit cheat -l
Cheats:
ability_charge_weapon      all_bellshrines            bellhome_black             give_linecaster            quill_red
ability_dash               all_crest_unlocks          bellhome_blue              max_everything             quill_white
ability_doublejump         all_crests                 bellhome_chrome            max_liquids                refresh
ability_drift              all_eva_upgrades           bellhome_red               max_rosaries               toggle_cloakless
ability_harpoon            all_fasttravel             bellhome_unpainted         max_shards                 toggle_curse
ability_needolin           all_fleas                  bellhome_white             max_tool_uses              toggle_flea_reveal
ability_needolin_down      all_health_masks           bellhome_yellow            memento_heart_clover       toggle_fly_mode
ability_needolin_up        all_maps                   capture                    memento_heart_coral        toggle_map_reveal
ability_silkspecial        all_reelbugs               complete_mushroom_quest    memento_heart_flower       toggle_permadeath_mode
ability_superjump          all_silk_spools            destroy_voidmasses         memento_heart_hunter       unkill
ability_sylphsong          all_spells                 easy_dice_game_win         overcharge_silk            unlock_terminus_door
ability_teleport           all_toolkits_and_pouches   easy_flea_games_win        overcharge_tools
ability_walljump           all_tools                  give_consumables           quill_none
all_abilities              all_weapon_upgrades        give_farsight              quill_purple
```

Always-active tools:

`silkedit alwaysactive` makes tools work without being equipped on a crest. It writes them to the same save slots as the [Simple Cheats](https://www.nexusmods.com/hollowknightsilksong/mods/19) mod. The game reads these slots itself, so the tools stay active without the mod installed.

Tools can be named by their in-game name or their name in the save. These tools are supported:

| In-game name      | Name in the save     |
|-------------------|----------------------|
| Ascendant's Grip  | Wallcling            |
| Barbed Bracelet   | Barbed Wire          |
| Claw Mirror       | Dazzle Bind          |
| Claw Mirrors      | Dazzle Bind Upgraded |
| Compass           | Compass              |
| Dead Bug's Purse  | Dead Mans Purse      |
| Deep Pearl        | Deep Pearl           |
| Druid's Eye       | Mosscreep Tool 1     |
| Druid's Eyes      | Mosscreep Tool 2     |
| Egg of Flealia    | Flea Charm           |
| Fractured Mask    | Fractured Mask       |
| Injector Band     | Quickbind            |
| Longclaw          | Longneedle           |
| Magma Bell        | Lava Charm           |
| Magnetite Brooch  | Rosary Magnet        |
| Magnetite Dice    | Magnetite Dice       |
| Memory Crystal    | Revenge Crystal      |
| Multibinder       | Multibind            |
| Pin Badge         | Pinstress Tool       |
| Pollip Pouch      | Poison Pouch         |
| Quick Sling       | Quick Sling          |
| Reserve Bind      | Reserve Bind         |
| Salt Satchel      | Salt Satchel         |
| Sawtooth Circlet  | Brolly Spike         |
| Scuttlebrace      | Scuttlebrace         |
| Shard Pendant     | Bone Necklace        |
| Shell Satchel     | Shell Satchel        |
| Silkspeed Anklets | Sprintmaster         |
| Snitch Pick       | Thief Claw           |
| Spider Strings    | Musician Charm       |
| Spool Extender    | Spool Extender       |
| Thief's Mark      | Thief Charm          |
| Trextant          | Treasure Tracker     |
| Volt Filament     | Zap Imbuement        |
| Warding Bell      | Bell Bind            |
| Weavelight        | White Ring           |
| Weighted Belt     | Weighted Anklet      |
| Wispfire Lantern  | Wisp Lantern         |
| Wreath of Purity  | Maggot Charm         |

Some of them have drawbacks or limits:

- Wispfire Lantern and Silkspeed Anklets use up silk.
- Multibinder heals more, but binding takes longer.
- Barbed Bracelet makes you take more damage, and Thief's Mark makes you lose rosaries when hit.
- Fractured Mask, Reserve Bind and Wreath of Purity run out, and are restored at a bench.
- Claw Mirrors and Druid's Eyes are upgrades of Claw Mirror and Druid's Eye. Add only the one you have.

Red tools and silk skills are not in the table because the game only lets them be used from a crest slot.

Selecting an always-active tool in the game's tool menu unequips it, which also takes it out of its always-active slot.

Adding a tool you haven't obtained yet, or one that isn't in the table, needs `--force`. Even with `--force`, the tool has to be one that the `all_tools`, `all_spells` or `give_linecaster` cheats can give.

Available Spawn Points

Note: The act shown is the expected act in the game when you'd normally get there. In most cases, however, you can ignore it and spawn anywhere during any act. Notable exceptions are the flea games during Act 1/2, or fleatopia during act 3. These will cause glitches.

Some spawn points have requirements, such as a bench that must already be unlocked. When they are not met, `zone` lists what is missing. Requirements that can be set safely are applied with `--force`; for example, the Pharloom Bay (Sea of Sorrow) spawn points expect the bay to have been opened by the courier quests, and `silkedit zone pharloombay --force` marks that as done. To zone without checking or applying them, use `--ignore` instead; the spawn point may then not behave as it would in a normal game.

```
$ silkedit zone -l
Shortcuts:
bonebottom           halfwayhome          sinnersroad          architect            weavenest_c
druid                yarnaby              bilewater            faypeak              abyss
marrow               bellhart             exhaustorgan         fleacamp1            pharloombay
docks                bellhome             ducts                fleacamp2            scourersfort_east
sauna                widow                cogcore              fleacamp3            scourersfort_meego
farfields            shellwood            songclave            fleatopia
seamstress           alchemist            spa                  fleagames
huntersmarch         blastedsteps         highhalls            surface
greymoor             pinstress            terminus             weavenest_a

Zones:
Shortcut           Act Zone
                     3 abyss.bell_fixed
                     3 abyss.north
abyss                3 abyss.south
bellhome             2 bellhart.bellhome
bellhart             1 bellhart.bench
                     1 bellhart.widow_bellshrine
widow                1 bellhart.widow_spawn
                     2 bilewater.bilehaven
                     2 bilewater.east
exhaustorgan         1 bilewater.exhaustorgan
bilewater            1 bilewater.station
pinstress            1 blastedsteps.pinstress
                     1 blastedsteps.south
blastedsteps         1 blastedsteps.station
surface              3 bordercaves.bench
                     2 choralchambers.center
                     2 choralchambers.northwest
                     2 choralchambers.southwest
spa                  2 choralchambers.spa
cogcore              2 cogcore.bench
                     2 cogcore.dancers_spawn
                     2 cogcore.melodytowers_spawn
                     3 cradle.destroyed
                     2 cradle.lace_spawn
terminus             1 cradle.terminus
                     3 deepdocks.bell_fixed
                     1 deepdocks.bellshrine
                     1 deepdocks.dash_spawn
docks                1 deepdocks.forgedaughter
                     3 deepdocks.fromabyss
sauna                2 deepdocks.sauna
                     1 deepdocks.upper
                     3 farfields.act3area
                     1 farfields.pilgrimsrest
seamstress           1 farfields.seamstress
                     3 farfields.soprano_spawn
                     3 farfields.sprintmaster
farfields            1 farfields.station
                     1 farfields.upperentrance
weavenest_c          1 farfields.weavenest_cindril
                     2 fay.cave
                     2 fay.climb
faypeak              2 fay.peak
                     2 fay.shakra
                     1 grandbellway.station
fleacamp3            2 grandgate.fleacamp_3
                     3 grandgate.nyleth_spawn
greymoor             1 greymoor.bellshrine
fleacamp2            1 greymoor.fleacamp_2
halfwayhome          1 greymoor.halfwayhome
                     1 greymoor.reaper_crest_spawn
                     1 greymoor.shakra
yarnaby              2 greymoor.yarnaby_spawn
highhalls            2 highhalls.station
huntersmarch         1 huntersmarch.trappedbench
                     2 karak.coraltower
                     2 karak.east
                     1 marrow.bellbeast_spawn
                     1 marrow.entrance
fleacamp1            1 marrow.fleacamp_1
                     1 marrow.jail_pinchallenge
marrow               1 marrow.station_bellshrine
                     2 memorium.default
                     1 memory.needolin
                     1 memory.silkheart_1
bonebottom           1 mossgrove.bonebottom
                     1 mossgrove.chapel
                     3 mossgrove.chapel_inside
                     1 mossgrove.church_spawn
druid                1 mossgrove.druid
                     1 mossgrove.gamestart_respawn
                     1 mossgrove.mosshome
                     3 mossgrove.shaman_crest_spawn
                     1 mossgrove.silkspear_spawn
                     1 mossgrove.wanderer_crest_spawn
                     2 pharloombay.dauntilus
                     2 pharloombay.dauntilus_2
                     2 pharloombay.drowneddepths_east
                     2 pharloombay.drowneddepths_north
                     2 pharloombay.drowneddepths_west
                     2 pharloombay.manor
scourersfort_east    2 pharloombay.scourersfort_east
scourersfort_meego   2 pharloombay.scourersfort_meego
                     2 pharloombay.submarine_manor
pharloombay          2 pharloombay.town
fleagames            3 putrifiedducts.fleafestival
fleatopia            2 putrifiedducts.fleatopia
                     2 putrifiedducts.huntress
ducts                2 putrifiedducts.station
                     1 shellwood.center
                     1 shellwood.clinggrip_respawn
                     2 shellwood.south
shellwood            1 shellwood.station_bellshrine
                     1 shellwood.west
                     2 shellwood.witch_crest_spawn
                     1 sinnersroad.east
                     1 sinnersroad.east_permadeathmode
sinnersroad          1 sinnersroad.west
                     1 slab.east
                     2 slab.firstsinner_spawn
                     1 slab.nw_inside
                     1 slab.nw_outside
                     1 slab.station
                     2 songclave.bellshrine
songclave            2 songclave.bench
architect            2 underworks.architect
                     2 underworks.harpoon_spawn
                     2 underworks.north_a
                     2 underworks.north_b
                     2 underworks.north_c
                     2 underworks.west
                     3 verdania.bench
weavenest_a          1 weavenest.atla_bench
                     1 weavenest.atla_eva_spawn
                     2 whisperingvaults.keeper
                     2 whisperingvaults.south
                     2 whiteward.default
                     2 wispthicket.default
alchemist            1 wormways.alchemist
                     2 wormways.sharpdart_spawn
```

Provided Permasaves:

```
$ silkedit permaload -l
v1.0_standard_mode_complete
v1.0_silksoul_mode_complete
v1.0_silksoul_mode_act3complete
v1.0_silksoul_mode_act2complete
v1.0_silksoul_mode_act1complete
v1.0_standard_mode_act1speedrun
v1.0_silksoul_mode_act2_pre_lace_and_witch
v1.0_silksoul_mode_cursed_mother_kill
v1.0_silksoul_mode_act3start
v1.0_standard_mode_newgame
v1.0_standard_mode_newgame_prehacked
dlc1_standard_mode_act1complete
dlc1_standard_mode_act2complete
dlc1_silksoul_mode_complete
dlc1_standard_mode_complete
```

Example journal list (without images). Entries are shown as a table, with each one's status (Complete, Incomplete or Unencountered) above its counts. The location text starts with the content the enemy belongs to (Base Game or Sea of Sorrow), which comes from each enemy's `Dlc` field in `enemylist.yaml`. With `--simple`, or in terminals narrower than 80 columns, each entry is shown on one line instead.

```
$ silkedit journal list incomplete
────────────────────────────────────────────────────────────────────────────────────────────────────
15. Hardbone Elder                                                                          Respawns
────────────────────────────────────────────────────────────────────────────────────────────────────
Unencountered │ Base Game | Hardbone Elders can be found in the northeast Far Fields during Act 3,
Needed     10 │ accessible from eastern Hunter's March with the Silk Soar.
Kills       0 │
Left       10 │
────────────────────────────────────────────────────────────────────────────────────────────────────
36. Covetous Pilgrim                                                                Does not respawn
────────────────────────────────────────────────────────────────────────────────────────────────────
Incomplete    │ Base Game | A total of three Covetous Pilgrims can be found throughout Pharloom, and
Needed      2 │ none of them respawn once killed. One can be found in Shellgrave before the start of
Kills       1 │ Act 3. Another appears at Shakra's former camp in Bilewater once Groal the Great is
Left        1 │ defeated. The last only appears in Act 3 at Bonegrave in Bone Bottom.
────────────────────────────────────────────────────────────────────────────────────────────────────
(...)
```

Example journal update (without images):

Before it starts, it asks once whether to also update enemies that do not respawn, meaning raise their kills or add them to the journal (all of them, none of them, or prompting at each one), such as bosses and enemies found only in arenas, since those exist in a fixed number in the game and not everyone may want to update them. Each enemy in `lib/silkedit/config/silksong/enemylist.yaml` has a `Respawning` field that decides this.

```
$ silkedit journal update complete
6 enemies that do not respawn, such as bosses, are incomplete. Update these as well? y = all, n = none, p = prompt for each (y/n/p): n
(...)
  Great Conchfly              Seen?  Y  Respawns?  N  Kills:    1 Needed:    2 Left:    1
    Does not respawn. Skipping.
* Roachfeeder                 Seen?  Y  Respawns?  Y  Kills:   20 Needed:   20 Left:    0
    Already Completed.
* Roachkeeper                 Seen?  Y  Respawns?  Y  Kills:   10 Needed:   10 Left:    0
    Already Completed.
  Last Judge                  Seen?  N  Respawns?  N  Kills:    0 Needed:    1 Left:    1
    Added to journal.
  Underpoke                   Seen?  N  Respawns?  Y  Kills:    0 Needed:   25 Left:   25
(...)
```


## Installation

Silkedit is available on **rubygems**, and *should* work cross-platform. I don't own an x86 Windows system to test it but if you have one and find that it doesn't work, feel free to submit a bug report or pull request!

If you already have ruby on your system, just run:

```bash
gem install silkedit
```

The RubyGems release (0.1.10) is older than this repository and doesn't include `alwaysactive`. To install from a clone of this repository instead, run this from its root:

```bash
bundle install
bundle exec rake install
```

If you don't already have ruby on your system, you will need to install it first.

### Windows

[https://rubyinstaller.org/downloads/](https://rubyinstaller.org/downloads/)

### MacOS

```bash
# Install Homebrew
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
# Install rbenv
brew install rbenv
# Install ruby
rbenv install "$(rbenv install -l | grep -v - | tail -1)"
```

### Linux

[https://github.com/rbenv/rbenv?tab=readme-ov-file#using-package-managers](https://github.com/rbenv/rbenv?tab=readme-ov-file#using-package-managers)

### Container (Linux)

To skip installing Ruby, run silkedit in a container with podman. Build the image from the root of this repository:

```bash
podman build -f container/Containerfile -t localhost/silkedit .
```

Then copy `container/silkedit` to a folder on your `PATH` and run it like the regular `silkedit` command. It mounts your Silksong save folder, keeps silkedit's backups in `~/.local/share/silkedit`, runs without network access, and won't start while the game is running. The variables at the top of the script change those defaults.

That check also rules out the quit-to-main-menu shortcut described at the top of this page, so quit the game completely first. The image contains a copy of silkedit, so rebuild it after updating this repository.

### KDE app (Linux)

`kde/` holds a desktop app for KDE Plasma that edits the same saves without the command line. It has the cheats, spawn points, always-active tools and enemy journal, and it can change any other value in the save. Changes stay in memory, where they can be undone, until you save. Each save makes a backup first, in the folder that `container/silkedit` uses.

The app is a compiled program and needs neither Ruby nor podman to run. Building it takes podman, but no development packages:

```bash
kde/build.sh install
```

This compiles the app in a Fedora container and installs it in `~/.local`, so it shows up in the application menu as Silkedit. Without `install`, the binary is left in `kde/build/bin/silkedit-kde`. It uses the system's Qt 6, KDE Frameworks 6 and Kirigami Addons, so the container has to match the Fedora version you run. The script picks that version itself on Fedora; elsewhere, set `SILKEDIT_FEDORA`.

The cheats, zones and enemies come from the YAML files in `lib/silkedit/config`, which are built into the binary. Rebuild the app after changing them. The code that applies them is a C++ port of the Ruby engine. `kde/tests/parity.sh <save.dat>` checks that both give the same result for every cheat, zone and tool, and `kde/tests/ui.sh <folder>` clicks through the app on a copy of the `user1.dat` and `user2.dat` in that folder.

If Silksong is running, the app asks before it saves. To use the quit-to-main-menu shortcut described at the top of this page, choose Save Anyway.

## Attribution

The enemy location descriptions shown by `silkedit journal` are taken from the [Hollow Knight Wiki](https://hollowknight.wiki), whose text is available under the [Creative Commons Attribution-ShareAlike 3.0](https://creativecommons.org/licenses/by-sa/3.0/) license. Each description is the text of the "Location" section of that enemy's wiki page (or pages), with wiki markup removed; a few are condensed from that section's tables or map captions, and those over 750 characters are reworded to fit. Some of this text has been modified or summarized by AI, so it may differ from the wiki's wording. They are stored in `lib/silkedit/config/silksong/enemylist.yaml` and remain under that license.

The enemy images are also sourced from the [Hollow Knight Wiki](https://hollowknight.wiki). They depict artwork from Hollow Knight: Silksong, which is the property of Team Cherry.

Silkedit is an unofficial tool and is not affiliated with or endorsed by Team Cherry or the Hollow Knight Wiki.

## Development

After checking out the repo, run `bin/setup` to install dependencies. Then, run `rake spec` to run the tests. You can also run `bin/console` for an interactive prompt that will allow you to experiment.

To install this gem onto your local machine, run `bundle exec rake install`. To release a new version, update the version number in `version.rb`, and then run `bundle exec rake release`, which will create a git tag for the version, push git commits and the created tag, and push the `.gem` file to [rubygems.org](https://rubygems.org).

## Contributing

Bug reports and pull requests are welcome on GitHub at https://github.com/akhoury6/silkedit. This project is intended to be a safe, welcoming space for collaboration, and contributors are expected to adhere to the [code of conduct](https://github.com/akhoury6/silkedit/blob/master/CODE_OF_CONDUCT.md).

## Code of Conduct

Everyone interacting in the Silkedit project's codebases, issue trackers, chat rooms and mailing lists is expected to follow the [code of conduct](https://github.com/akhoury6/silkedit/blob/master/CODE_OF_CONDUCT.md).
